#pragma once

#include <QMatrix4x4>
#include <QSet>
#include <QVector3D>
#include <QtMath>

#include <algorithm>
#include <cmath>

struct Camera
{
    QVector3D position{0.0f, 1.50f, 0.25f};
    float yaw = 0.0f;
    float pitch = -27.0f;

    QVector3D forward() const
    {
        const float y = qDegreesToRadians(yaw);
        const float p = qDegreesToRadians(pitch);
        return {std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)};
    }

    void turn(float dx, float dy)
    {
        yaw += dx * 0.25f;
        pitch = std::clamp(pitch - dy * 0.25f, -89.0f, 89.0f);
    }

    void move(const QSet<int>& keys, float seconds)
    {
        const QVector3D up(0, 1, 0);
        const QVector3D front = forward();
        const QVector3D right = QVector3D::crossProduct(front, up).normalized();
        QVector3D direction;
        if (keys.contains(Qt::Key_W)) direction += front;
        if (keys.contains(Qt::Key_S)) direction -= front;
        if (keys.contains(Qt::Key_D)) direction += right;
        if (keys.contains(Qt::Key_A)) direction -= right;
        if (keys.contains(Qt::Key_E)) direction += up;
        if (keys.contains(Qt::Key_Q)) direction -= up;

        const float speed = keys.contains(Qt::Key_Shift) ? 4.0f : 1.5f;
        position += direction.normalized() * speed * seconds;
    }
};
