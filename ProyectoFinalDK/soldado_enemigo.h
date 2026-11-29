#pragma once
#include <QPointF>
#include <QRectF>

class Soldado
{
public:
    enum class Estado { Inactivo, Cayendo, Patrullando, Persiguiendo, Disparando, Muerto };
    Soldado();
    void activar(const QPointF& posicion);
    void actualizar(double deltaTime, const QPointF& objetivo);
    void configurarBarco(double superficie, double limiteIzquierdo, double limiteDerecho);
    void recibirDanio(int cantidad);
    bool activo() const { return m_activo; }
    bool debeDisparar();
    QPointF posicion() const { return m_posicion; }
    QRectF rectangulo() const { return QRectF(m_posicion.x(), m_posicion.y(), 42.0, 55.0); }
    Estado estado() const { return m_estado; }
    int cuadroAnimacion() const { return m_cuadroAnimacion; }
    bool mirandoDerecha() const { return m_mirandoDerecha; }

    // --- Mejora de movimiento ---
    void desplazar(double dx);          // viaja junto con el barco donde está parado
    void caer();                        // se queda sin cubierta y cae al río
    bool visible() const { return m_activo || m_tiempoMuerte > 0.0; }
    double progresoMuerte() const { return 1.0 - m_tiempoMuerte / DURACION_MUERTE; }
private:
    static constexpr double DURACION_MUERTE = 0.6;

    QPointF m_posicion;
    double m_velocidadY;
    double m_tiempoDisparo;
    double m_superficie;
    double m_limiteIzquierdo;
    double m_limiteDerecho;
    double m_tiempoAnimacion;
    int m_cuadroAnimacion;
    bool m_mirandoDerecha;
    int m_vida;
    Estado m_estado;
    bool m_activo;

    double m_velocidadX = 0.0;          // aceleración suave en lugar de velocidad instantánea
    int m_direccionPatrulla = 1;
    double m_tiempoPausa = 0.0;
    double m_tiempoAterrizaje = 0.0;
    double m_tiempoFogonazo = 0.0;      // el fogonazo solo se ve cuando realmente dispara
    double m_tiempoMuerte = 0.0;
    bool m_pasoAlterno = false;
};
