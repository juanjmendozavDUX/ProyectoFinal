#include "barco.h"
#include <cmath>

Barco::Barco() : m_posicion(), m_base(), m_velocidad(0.0), m_tipo(0), m_activo(false) {}

void Barco::activar(const QPointF& posicion, int tipo)
{
    m_base = posicion;
    m_posicion = posicion;
    m_tipo = tipo;
    m_velocidad = 48.0;
    m_activo = true;
}

void Barco::desactivar() { m_activo = false; }

void Barco::actualizar(double deltaTime)
{
    if (!m_activo) return;

    static double faseGlobal = 0.0;
    faseGlobal += deltaTime * 0.35;
    const double variacion = std::sin(faseGlobal + m_tipo * 2.094) * 14.0;
    const double velocidadActual = m_velocidad + variacion;

    m_posicion.rx() += velocidadActual * deltaTime;
    if (m_posicion.x() > 975.0)
        m_posicion.setX(-250.0);
}