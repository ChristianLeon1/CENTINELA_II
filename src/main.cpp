// AÑO: 2026 CREADOR: Ramírez León Christian Yael
//
// Estación Terrena CENTINELA II — versión C++ / Qt Quick.
//
// Hilos de la aplicación:
//   - GUI        : bindings QML y lógica de la interfaz (ligera).
//   - Render     : scene graph de Qt Quick (render loop "threaded"); envía
//                  todo a la GPU dedicada mediante RHI (OpenGL o Vulkan).
//   - Serial     : SerialWorker (lectura, parseo, log CSV, simulación).
//   - Pool de Qt : carga de teselas del mapa, triangulación de Shapes y
//                  cálculo de la duración de los CSV.

#include "backend.h"
#include "configmanager.h"
#include "paths.h"
#include "serialworker.h"
#include "telemetryhub.h"
#include "theme.h"
#include "tintimageprovider.h"

#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QSurfaceFormat>
#include <QThread>
#include <QtDebug>

namespace {

void configurarEntornoGpu()
{
    // GPU dedicada en equipos híbridos (Mesa: Radeon RX 6500M en lugar de la
    // integrada). Aplica tanto a OpenGL como a Vulkan (capa device-select).
    if (qEnvironmentVariableIsEmpty("DRI_PRIME"))
        qputenv("DRI_PRIME", "1");
    // Render loop con hilo propio: el hilo GUI nunca espera a la GPU
    if (qEnvironmentVariableIsEmpty("QSG_RENDER_LOOP"))
        qputenv("QSG_RENDER_LOOP", "threaded");
}

QString nombreApi(QSGRendererInterface::GraphicsApi api)
{
    switch (api) {
    case QSGRendererInterface::OpenGL: return QStringLiteral("OpenGL");
    case QSGRendererInterface::Vulkan: return QStringLiteral("Vulkan");
    case QSGRendererInterface::Direct3D11: return QStringLiteral("Direct3D 11");
    case QSGRendererInterface::Direct3D12: return QStringLiteral("Direct3D 12");
    case QSGRendererInterface::Metal: return QStringLiteral("Metal");
    case QSGRendererInterface::Software: return QStringLiteral("Software (CPU)");
    default: return QStringLiteral("desconocida");
    }
}

} // namespace

int main(int argc, char* argv[])
{
    configurarEntornoGpu();

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("CENTINELA II"));
    QGuiApplication::setOrganizationName(QStringLiteral("ORBITAL"));
    QGuiApplication::setApplicationVersion(QStringLiteral("2.0.0"));
    // Debe coincidir con el nombre del .desktop: así el escritorio (Wayland
    // app_id / X11 WM_CLASS) asocia la ventana con su lanzador e ícono
    QGuiApplication::setDesktopFileName(QStringLiteral("centinela"));
    QGuiApplication::setWindowIcon(QIcon(Paths::logoFile()));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Estación Terrena CENTINELA II"));
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption optVulkan(QStringLiteral("vulkan"), QStringLiteral("Renderizar con Vulkan en lugar de OpenGL."));
    QCommandLineOption optVentana(QStringLiteral("ventana"), QStringLiteral("No usar pantalla completa tras el Pre-Flight."));
    parser.addOption(optVulkan);
    parser.addOption(optVentana);
    parser.process(app);

    // --- Backend gráfico (RHI) ---
    const QString apiCfg = ConfigManager::instance()->get(QStringLiteral("graphics_api"), QStringLiteral("opengl")).toString();
    const bool vulkan = parser.isSet(optVulkan) || apiCfg.compare(QLatin1String("vulkan"), Qt::CaseInsensitive) == 0;
    QQuickWindow::setGraphicsApi(vulkan ? QSGRendererInterface::Vulkan : QSGRendererInterface::OpenGL);

    QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
    fmt.setDepthBufferSize(24);
    fmt.setStencilBufferSize(8);
    fmt.setSamples(4);      // MSAA 4x: bordes suaves de gráficas, indicadores y texto
    fmt.setSwapInterval(1); // vsync
    QSurfaceFormat::setDefaultFormat(fmt);

    QQuickStyle::setStyle(QStringLiteral("Basic"));

    // --- Tipografía y tema (antes de crear cualquier ventana) ---
    QString familia = QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
    const int fontId = QFontDatabase::addApplicationFont(Paths::fontFile());
    if (fontId != -1 && !QFontDatabase::applicationFontFamilies(fontId).isEmpty())
        familia = QFontDatabase::applicationFontFamilies(fontId).constFirst();
    else
        qWarning() << "No se pudo cargar la fuente" << Paths::fontFile();
    const QString mono = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    QFont fuente(familia, 10);
    QGuiApplication::setFont(fuente);
    Theme::instance()->setFontFamilies(familia, mono);
    Theme::instance()->setTema(ConfigManager::instance()->get(QStringLiteral("tema"), QStringLiteral("oscuro")).toString(), false);

    // --- Hilo del worker serial ---
    TelemetryHub hub;
    QThread hiloSerial;
    hiloSerial.setObjectName(QStringLiteral("SerialWorker"));
    auto* worker = new SerialWorker(&hub);
    worker->moveToThread(&hiloSerial);
    QObject::connect(&hiloSerial, &QThread::started, worker, &SerialWorker::init);
    QObject::connect(&hiloSerial, &QThread::finished, worker, &QObject::deleteLater);

    Backend* backend = Backend::instance();
    backend->attach(&hub, worker);
    hiloSerial.start(QThread::HighPriority);

    // --- Interfaz ---
    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("tint"), new TintImageProvider(Paths::logoFile()));
    engine.setInitialProperties({{QStringLiteral("pantallaCompleta"), !parser.isSet(optVentana)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("Centinela", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    // Informe de la GPU realmente usada (útil para confirmar la dedicada)
    if (auto* ventana = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst())) {
        QObject::connect(ventana, &QQuickWindow::sceneGraphInitialized, ventana, [ventana, backend] {
            // Se ejecuta en el hilo de render, con el contexto activo
            const auto api = ventana->rendererInterface()->graphicsApi();
            QString info = nombreApi(api);
            if (api == QSGRendererInterface::OpenGL) {
                if (QOpenGLContext* ctx = QOpenGLContext::currentContext()) {
                    const auto* r = reinterpret_cast<const char*>(ctx->functions()->glGetString(GL_RENDERER));
                    if (r)
                        info += QStringLiteral(" · ") + QString::fromLatin1(r);
                }
            }
            qInfo().noquote() << "[GPU]" << info;
            QMetaObject::invokeMethod(backend, [backend, info] { backend->setGpuInfo(info); },
                                      Qt::QueuedConnection);
        }, Qt::DirectConnection);
    }

    // --- Cierre ordenado: el puerto se cierra DENTRO del hilo del worker ---
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&] {
        if (hiloSerial.isRunning()) {
            QMetaObject::invokeMethod(worker, &SerialWorker::stopConnection, Qt::BlockingQueuedConnection);
            hiloSerial.quit();
            hiloSerial.wait(2000);
        }
    });

    return app.exec();
}
