#include "trackpadorbit.h"
#include "viewerbackend.h"

#include <gtest/gtest.h>

#include <QEventLoop>
#include <QGuiApplication>
#include <QNativeGestureEvent>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlListReference>
#include <QTimer>
#include <QTouchDevice>
#include <QWheelEvent>
#include <QtDataVisualization/QSurface3DSeries>

using namespace QtDataVisualization;

namespace {

QVariantMap normalNoise(double mean = 0.0)
{
    return {{"type", "normal"}, {"mean", mean}, {"sigma", 0.0}};
}

QVariantMap pointPeak(int shape, int h, int v, int amplitude)
{
    return {{"shape", shape}, {"azimuth", h}, {"elevation", v},
            {"amplitude", amplitude}, {"width", 0.0}};
}

bool waitForSurface(ViewerBackend& backend)
{
    if (backend.busy()) {
        QEventLoop loop;
        QObject::connect(&backend, &ViewerBackend::busyChanged, &loop, [&] {
            if (!backend.busy())
                loop.quit();
        });
        QTimer::singleShot(10000, &loop, &QEventLoop::quit);
        loop.exec();
    }
    return !backend.busy();
}

TEST(ViewerBackendTest, PreservesPeaksWithinDisplayBinsAndKeepsAngularEndpoints)
{
    ViewerBackend backend;
    QSurface3DSeries series;
    backend.generate(&series, {pointPeak(2, 173, 13, 19)}, normalNoise(4), 1, 1, 42, false);
    EXPECT_TRUE(backend.busy());
    ASSERT_TRUE(waitForSurface(backend));
    ASSERT_TRUE(backend.error().isEmpty()) << backend.error().toStdString();
    const auto* proxy = series.dataProxy();
    ASSERT_EQ(proxy->rowCount(), 91);
    ASSERT_EQ(proxy->columnCount(), 181);
    EXPECT_EQ(proxy->itemAt(0, 0)->position(), QVector3D(0, 4, -90));
    EXPECT_EQ(proxy->itemAt(90, 180)->position(), QVector3D(360, 4, 90));

    int peakBins = 0;
    for (const auto* row : *proxy->array()) {
        for (const auto& point : *row) {
            if (point.y() == 23.0f) {
                ++peakBins;
                EXPECT_NEAR(point.x(), 173, 1.0);
                EXPECT_NEAR(point.z(), 13, 1.0);
            } else {
                ASSERT_FLOAT_EQ(point.y(), 4);
            }
        }
    }
    EXPECT_EQ(peakBins, 1);
    EXPECT_TRUE(backend.summary().contains("361 × 181"));
}

TEST(ViewerBackendTest, RejectsBadControlsAndRecoversOnValidInput)
{
    ViewerBackend backend;
    QObject wrongType;
    QSurface3DSeries series;
    backend.generate(&wrongType, {}, normalNoise(), 1, 1, 42, false);
    EXPECT_TRUE(backend.error().contains(QStringLiteral("поверхност")));
    EXPECT_FALSE(backend.busy());
    backend.generate(&series, {pointPeak(3, 0, 0, 1)}, normalNoise(), 1, 1, 42, false);
    EXPECT_TRUE(backend.error().contains(QStringLiteral("форма пика")));
    EXPECT_FALSE(backend.busy());
    backend.generate(&series, {}, {{"type", "unknown"}}, 1, 1, 42, false);
    EXPECT_TRUE(backend.error().contains(QStringLiteral("тип шума")));
    EXPECT_FALSE(backend.busy());
    backend.generate(&series, {}, normalNoise(), 5, 1, 42, false);
    ASSERT_TRUE(waitForSurface(backend));
    EXPECT_TRUE(backend.error().contains("step", Qt::CaseInsensitive));
    EXPECT_EQ(series.dataProxy()->rowCount(), 0);

    backend.generate(&series, {}, {{"type", "uniform"}, {"min", -7}, {"max", -7}}, 1, 1, 42, false);
    ASSERT_TRUE(waitForSurface(backend));
    EXPECT_TRUE(backend.error().isEmpty());
    ASSERT_EQ(series.dataProxy()->rowCount(), 91);
    EXPECT_FLOAT_EQ(series.dataProxy()->itemAt(0, 0)->y(), 7);
}

TEST(ViewerBackendTest, LatestFullRequestWinsOverPreviewAndQueuedRequests)
{
    ViewerBackend backend;
    QSurface3DSeries series;
    backend.generate(&series, {}, normalNoise(3), 0.5, 1, 42, true);
    backend.generate(&series, {}, normalNoise(9), 0.5, 0.5, 42, false);
    backend.generate(&series, {}, normalNoise(17), 1, 1, 42, false);
    ASSERT_TRUE(waitForSurface(backend));
    ASSERT_TRUE(backend.error().isEmpty());
    ASSERT_EQ(series.dataProxy()->columnCount(), 181);
    ASSERT_EQ(series.dataProxy()->rowCount(), 91);
    EXPECT_FLOAT_EQ(series.dataProxy()->itemAt(0, 0)->y(), 17);
    EXPECT_FALSE(backend.summary().contains(QStringLiteral("Предпросмотр")));
}

TEST(ViewerBackendTest, PreviewCoarsensGridForFivePeaks)
{
    ViewerBackend backend;
    QSurface3DSeries series;
    QVariantList peaks;
    for (int i = 0; i < 5; ++i)
        peaks.append(pointPeak(i % 3, 180, 0, 2));
    backend.generate(&series, peaks, normalNoise(), 0.1, 0.25, 42, true);
    ASSERT_TRUE(waitForSurface(backend));
    ASSERT_TRUE(backend.error().isEmpty());
    EXPECT_TRUE(backend.summary().contains(QStringLiteral("Предпросмотр")));
    EXPECT_TRUE(backend.summary().contains("361 × 181"));
    ASSERT_EQ(series.dataProxy()->columnCount(), 181);
    ASSERT_EQ(series.dataProxy()->rowCount(), 91);
    EXPECT_FLOAT_EQ(series.dataProxy()->itemAt(45, 90)->y(), 10);
}

struct OrbitScene {
    QTouchDevice touchpad;
    QQuickWindow window;
    Q3DCamera camera;
    TrackpadOrbit orbit;

    OrbitScene()
    {
        window.resize(200, 200);
        orbit.setParentItem(window.contentItem());
        touchpad.setType(QTouchDevice::TouchPad);
        orbit.setSize(QSizeF(75, 75));
        orbit.setPosition(QPointF(25, 25));
        orbit.setCamera(&camera);
        camera.setXRotation(0);
        camera.setYRotation(30);
    }

    ~OrbitScene()
    {
        // Allow the item's windowChanged handler to detach while the item is still alive.
        orbit.setParentItem(nullptr);
    }

    void wheel(QPointF pos, QPoint pixels, QPoint angle, Qt::ScrollPhase phase)
    {
        QWheelEvent event(pos, pos, pixels, angle, Qt::NoButton, Qt::NoModifier, phase, false);
        QCoreApplication::sendEvent(&window, &event);
    }

    void pinch(double scaleDelta)
    {
        const QPointF pos(50, 50);
        QNativeGestureEvent event(Qt::ZoomNativeGesture, &touchpad, pos, pos, pos, scaleDelta, 0, 0);
        QCoreApplication::sendEvent(&window, &event);
    }
};

TEST(TrackpadOrbitTest, PansInsideGraphAndLeavesMouseWheelAndOutsideMotionAlone)
{
    OrbitScene scene;
    scene.wheel({50, 50}, {10, 5}, {}, Qt::ScrollUpdate);
    EXPECT_FLOAT_EQ(scene.camera.xRotation(), -4);
    EXPECT_FLOAT_EQ(scene.camera.yRotation(), 32);
    scene.wheel({50, 50}, {}, {80, 40}, Qt::ScrollUpdate);
    EXPECT_FLOAT_EQ(scene.camera.xRotation(), -8);
    EXPECT_FLOAT_EQ(scene.camera.yRotation(), 34);
    scene.wheel({10, 10}, {10, 5}, {}, Qt::ScrollUpdate);
    scene.wheel({50, 50}, {}, {0, 120}, Qt::NoScrollPhase);
    scene.orbit.setEnabled(false);
    scene.wheel({50, 50}, {10, 5}, {}, Qt::ScrollUpdate);
    EXPECT_FLOAT_EQ(scene.camera.xRotation(), -8);
    EXPECT_FLOAT_EQ(scene.camera.yRotation(), 34);
}

TEST(TrackpadOrbitTest, PinchZoomRespectsCameraLimits)
{
    OrbitScene scene;
    scene.camera.setMinZoomLevel(50);
    scene.camera.setMaxZoomLevel(200);
    scene.camera.setZoomLevel(100);
    scene.pinch(0.25);
    EXPECT_FLOAT_EQ(scene.camera.zoomLevel(), 125);
    scene.pinch(1.0);
    EXPECT_FLOAT_EQ(scene.camera.zoomLevel(), 200);
    scene.pinch(-0.9);
    EXPECT_FLOAT_EQ(scene.camera.zoomLevel(), 50);
}

bool waitForNextArray(QSurfaceDataProxy* proxy)
{
    QEventLoop loop;
    bool received = false;
    QObject::connect(proxy, &QSurfaceDataProxy::arrayReset, &loop, [&] {
        received = true;
        loop.quit();
    });
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);
    loop.exec();
    return received;
}

TEST(ViewerQmlTest, StartsWithOnePeakAndCanGenerateWithNoPeaks)
{
    QOffscreenSurface surface;
    surface.create();
    QOpenGLContext gl;
    if (!surface.isValid() || !gl.create() || !gl.makeCurrent(&surface))
        GTEST_SKIP() << "Qt Data Visualization requires an OpenGL display (e.g. xvfb-run).";
    gl.doneCurrent();

    qmlRegisterType<TrackpadOrbit>("Synconv.Viewer", 1, 0, "TrackpadOrbit");
    ViewerBackend backend;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("viewer", &backend);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    ASSERT_EQ(engine.rootObjects().size(), 1);
    QObject* root = engine.rootObjects().first();
    auto* selector = root->findChild<QObject*>("peakSelector");
    auto* add = root->findChild<QObject*>("addPeak");
    auto* remove = root->findChild<QObject*>("removePeak");
    auto* graph = root->findChild<QObject*>("surfaceGraph");
    ASSERT_NE(selector, nullptr);
    ASSERT_NE(add, nullptr);
    ASSERT_NE(remove, nullptr);
    ASSERT_NE(graph, nullptr);
    for (const char* name : {"stepHSelector", "stepVSelector"}) {
        const auto* steps = root->findChild<QObject*>(name);
        ASSERT_NE(steps, nullptr);
        EXPECT_EQ(steps->property("count").toInt(), 4);
        EXPECT_EQ(steps->property("currentText").toString(), QStringLiteral("1°"));
    }
    const QQmlListReference seriesList(graph, "seriesList", &engine);
    ASSERT_EQ(seriesList.count(), 1);
    auto* series = qobject_cast<QSurface3DSeries*>(seriesList.at(0));
    ASSERT_NE(series, nullptr);
    auto* proxy = series->dataProxy();
    ASSERT_TRUE(waitForNextArray(proxy));
    EXPECT_TRUE(backend.summary().contains("75.00"));
    EXPECT_EQ(selector->property("count").toInt(), 1);
    ASSERT_TRUE(QMetaObject::invokeMethod(add, "clicked"));
    EXPECT_EQ(selector->property("count").toInt(), 2);
    ASSERT_TRUE(QMetaObject::invokeMethod(remove, "clicked"));
    ASSERT_TRUE(QMetaObject::invokeMethod(remove, "clicked"));
    EXPECT_EQ(selector->property("count").toInt(), 0);
    EXPECT_FALSE(remove->property("enabled").toBool());

    ASSERT_TRUE(waitForNextArray(proxy));
    ASSERT_TRUE(backend.error().isEmpty()) << backend.error().toStdString();
    ASSERT_GT(proxy->rowCount(), 0);
    EXPECT_TRUE(backend.summary().contains("0.00"));
    for (const auto* row : *proxy->array())
        for (const auto& item : *row)
            ASSERT_FLOAT_EQ(item.y(), 0);
}

} // namespace

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    if (GTEST_FLAG_GET(list_tests))
        return RUN_ALL_TESTS();
    // CLI-only CI jobs can run the backend and camera checks without a display.
#if defined(Q_OS_MACOS) || defined(Q_OS_LINUX)
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM") && !qEnvironmentVariableIsSet("DISPLAY")
        && !qEnvironmentVariableIsSet("WAYLAND_DISPLAY"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
#endif
    QGuiApplication app(argc, argv);
    return RUN_ALL_TESTS();
}
