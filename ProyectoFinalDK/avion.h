#pragma once
#include <QPointF>
#include <QRectF>

class Avion
{
public:
    Avion();
    void activar(const QPointF& posicion, double velocidad, int vida = 2);
    void desactivar();
    void actualizar(double deltaTime);
    void recibirDanio(int cantidad);
    bool activo() const { return m_activo; }
    bool debeLanzarSoldado();
    bool debeLanzarBomba(const QPointF& objetivo);
    QPointF posicion() const { return m_posicion; }
    bool vaHaciaLaDerecha() const { return m_velocidad > 0.0; }
    QRectF rectangulo() const { return QRectF(m_posicion.x(), m_posicion.y(), 100.0, 45.0); }
private:
    QPointF m_posicion;
    double m_velocidad;
    double m_tiempoLanzamiento;
    double m_tiempoBomba;
    double m_tiempoInvulnerable = 0.0;
    int m_vida = 2;
    bool m_lanzo;
    bool m_activo;
};