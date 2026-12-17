#pragma once

#include "camera.h"
#include "gltfloader/gltfloader.h"
#include "openglwidget.h"

#include <QElapsedTimer>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QWindow>

class Window : public OpenGLWidget
{
    Q_OBJECT

public:
    Window();
    ~Window();

    void onInit() override;
    void onRender() override;
    void onResize(size_t width, size_t height) override;

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    Camera camera_;
    QSet<int> keys_;
    QPointF lastMousePosition_;

    int morphPercent_ = 0;
    int sunIntensity_ = 90;
    int spotIntensity_ = 75;

    GLint viewPosUniform_ = -1;
    GLint morphUniform_ = -1;
    GLint sunIntensityUniform_ = -1;
    GLint spotDirectionUniform_ = -1;
    GLint spotIntensityUniform_ = -1;
    GLint lightColorUniform_ = -1;

    GLint modelUniform_ = -1;
    GLint viewUniform_ = -1;
    GLint projectionUniform_ = -1;

    QElapsedTimer timer_;

    QMatrix4x4 model_;
    QMatrix4x4 view_;
    QMatrix4x4 projection_;

    std::unique_ptr<GltfModel> gltfmodel_;

    QOpenGLBuffer vbo_{QOpenGLBuffer::Type::VertexBuffer};
    QOpenGLBuffer ibo_{QOpenGLBuffer::Type::IndexBuffer};
    QOpenGLVertexArrayObject vao_;

    std::unique_ptr<QOpenGLShaderProgram> program_;

    bool animated_ = true;
};
