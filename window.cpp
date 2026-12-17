#include "window.h"

#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QSlider>
#include <QVBoxLayout>
#include <iostream>

Window::Window()
{
    // Add label for FPS
    auto* fpsLabel = new QLabel("FPS: 0", this);
    fpsLabel->setStyleSheet("QLabel { color: white; }");
    fpsLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    fpsLabel->adjustSize();
    fpsLabel->move(0, 0);
    fpsLabel->raise();

    connect(this, &Window::fpsUpdated, [fpsLabel](double fps) {
        fpsLabel->setText(QString("FPS: %1").arg(fps, 0, 'f', 0));
        fpsLabel->adjustSize();
    });

    setFocusPolicy(Qt::StrongFocus);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addStretch();

    auto* bar = new QWidget(this);
    bar->setAutoFillBackground(true);
    layout->addWidget(bar);
    auto* controls = new QHBoxLayout(bar);

    auto addSlider = [this, controls](const QString& name, int& setting, int maximum) {
        auto* slider = new QSlider(Qt::Horizontal);
        slider->setAccessibleName(name);
        slider->setFocusPolicy(Qt::NoFocus);
        slider->setRange(0, maximum);
        auto* value = new QLabel;
        value->setMinimumWidth(value->fontMetrics().horizontalAdvance("000%"));
        auto updateValue = [value, &setting](int v) {
            setting = v;
            value->setText(QString::number(v) + "%");
        };
        slider->setValue(setting);
        updateValue(setting);
        connect(slider, &QSlider::valueChanged, this, updateValue);
        controls->addWidget(new QLabel(name));
        controls->addWidget(slider, 1);
        controls->addWidget(value);
    };

    addSlider("Morph", morphPercent_, 100);
    controls->addSpacing(20);
    addSlider("Sun", sunIntensity_, 150);
    controls->addSpacing(20);
    addSlider("Spotlight", spotIntensity_, 200);
}

Window::~Window()
{
    program_.reset();
}

void Window::onInit()
{
    // Configure shaders
    program_ = std::make_unique<QOpenGLShaderProgram>(this);
    program_->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/template.vs");
    program_->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/template.fs");
    if (!program_->link()) {
        qDebug() << "Ошибка линковки:" << program_->log();
    }
    program_->bind();

    // models/christmas_village.glb
    // models/coliseum.glb
    // models/portal_gun.glb

    gltfmodel_ = std::make_unique<GltfModel>();
    GltfLoader loader = GltfLoader();
    int result = loader.loadModel(*gltfmodel_, ":/models/coliseum.glb");
    if (result != 0) {
        qDebug() << "Ошибка загрузки модели";
    }

    gltfmodel_->translateToCoordinates(0.0, 0.0, 0.0);
    gltfmodel_->fitToBoundingBox(1.0, 1.0, 1.0);
    gltfmodel_->onInit(*program_);

    // Configure uniforms
    modelUniform_ = program_->uniformLocation("model");
    viewUniform_ = program_->uniformLocation("view");
    projectionUniform_ = program_->uniformLocation("projection");

    viewPosUniform_ = program_->uniformLocation("view_pos");
    morphUniform_ = program_->uniformLocation("morph");
    sunIntensityUniform_ = program_->uniformLocation("sun_intensity");
    spotDirectionUniform_ = program_->uniformLocation("spot_direction");
    spotIntensityUniform_ = program_->uniformLocation("spot_intensity");
    lightColorUniform_ = program_->uniformLocation("light_color");

    program_->bind();
    program_->setUniformValue(lightColorUniform_, QVector3D(1.0f, 0.88f, 0.72f));
    program_->release();

    // Start timer for animation (if needed)
    timer_.start();

    // Еnable depth test and face culling
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    glClearColor(0.055f, 0.073f, 0.105f, 1.0f);
    // Clear all FBO buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Window::onRender()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    model_.setToIdentity();
    model_.translate(0, 0, -3);
    model_.rotate(148, 0, 1, 0);
    model_.scale(2.6f);

    const float seconds = std::min(timer_.nsecsElapsed() * 1e-9f, 0.1f);
    timer_.restart();
    camera_.move(keys_, seconds);
    view_.setToIdentity();
    view_.lookAt(camera_.position, camera_.position + camera_.forward(), QVector3D(0, 1, 0));

    // Bind shader program
    program_->bind();

    // Update uniform values
    program_->setUniformValue(modelUniform_, model_);
    program_->setUniformValue(viewUniform_, view_);
    program_->setUniformValue(projectionUniform_, projection_);

    program_->setUniformValue(viewPosUniform_, camera_.position);
    program_->setUniformValue(morphUniform_, morphPercent_ / 100.0f);

    program_->setUniformValue(sunIntensityUniform_, sunIntensity_ / 100.0f);

    program_->setUniformValue(spotDirectionUniform_, camera_.forward());
    program_->setUniformValue(spotIntensityUniform_, spotIntensity_ / 100.0f);

    program_->release();

    gltfmodel_->onRender(*program_);

    if (animated_)
        update();
}

void Window::onResize(const size_t width, const size_t height)
{
    // Configure viewport
    glViewport(0, 0, static_cast<GLint>(width), static_cast<GLint>(height));

    // Configure matrix
    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    const auto zNear = 0.1f;
    const auto zFar = 100.0f;
    const auto fov = 60.0f;
    projection_.setToIdentity();
    projection_.perspective(fov, aspect, zNear, zFar);
}

void Window::keyPressEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat()) return;
    if (event->key() == Qt::Key_R) {
        camera_ = Camera{};
        return;
    }
    keys_.insert(event->key());
}

void Window::keyReleaseEvent(QKeyEvent* event)
{
    if (!event->isAutoRepeat()) keys_.remove(event->key());
}

void Window::focusOutEvent(QFocusEvent* event)
{
    keys_.clear();
    OpenGLWidget::focusOutEvent(event);
}

void Window::mousePressEvent(QMouseEvent* event)
{
    lastMousePosition_ = event->position();
}

void Window::mouseMoveEvent(QMouseEvent* event)
{
    if (!(event->buttons() & Qt::LeftButton)) return;
    const QPointF delta = event->position() - lastMousePosition_;
    lastMousePosition_ = event->position();
    camera_.turn(delta.x(), delta.y());
}
