#include "soldado_enemigo.h"
#include <QRandomGenerator>
#include <QtGlobal>
#include <algorithm>
#include <cmath>

namespace {
constexpr double GRAVEDAD = 900.0;
constexpr double VELOCIDAD_PERSECUCION = 55.0;   // misma velocidad de persecución que antes
constexpr double VELOCIDAD_PATRULLA = 30.0;
constexpr double ACELERACION = 240.0;            // arranca y frena suave, sin tirones

double aleatorio(double minimo, double maximo)
{
    return minimo + QRandomGenerator::global()->generateDouble() * (maximo - minimo);
}
}

Soldado::Soldado() : m_posicion(), m_velocidadY(0.0), m_tiempoDisparo(0.0), m_superficie(540.0), m_limiteIzquierdo(0.0), m_limiteDerecho(930.0), m_tiempoAnimacion(0.0), m_cuadroAnimacion(0), m_mirandoDerecha(true), m_vida(40), m_estado(Estado::Inactivo), m_activo(false) {}

void Soldado::activar(const QPointF& posicion)
{
    m_posicion = posicion; m_velocidadY = 0.0; m_tiempoDisparo = 0.7; m_superficie = 540.0; m_limiteIzquierdo = 0.0; m_limiteDerecho = 930.0; m_tiempoAnimacion = 0.0; m_cuadroAnimacion = 0; m_mirandoDerecha = true; m_vida = 40;
    m_velocidadX = 0.0; m_direccionPatrulla = (posicion.x() < 480.0) ? 1 : -1; m_tiempoPausa = 0.0;
    m_tiempoAterrizaje = 0.0; m_tiempoFogonazo = 0.0; m_tiempoMuerte = 0.0; m_pasoAlterno = false;
    m_estado = Estado::Cayendo; m_activo = true;
}

void Soldado::actualizar(double dt, const QPointF& objetivo)
{
    if (!m_activo) {
        // Derrotado: sale despedido hacia atrás y cae (solo visual, ya no colisiona)
        if (m_tiempoMuerte > 0.0) {
            m_tiempoMuerte = std::max(0.0, m_tiempoMuerte - dt);
            m_velocidadY += GRAVEDAD * dt;
            m_posicion.rx() += m_velocidadX * dt;
            m_posicion.ry() += m_velocidadY * dt;
        }
        return;
    }
    if (m_estado == Estado::Cayendo) {
        m_velocidadY += GRAVEDAD * dt; m_posicion.ry() += m_velocidadY * dt;
        if (m_posicion.y() >= m_superficie) {
            m_posicion.setY(m_superficie);
            m_velocidadY = 0.0;
            m_velocidadX = 0.0;
            m_estado = Estado::Persiguiendo;
            m_tiempoAterrizaje = 0.2;   // se afirma un instante al caer en cubierta
        }
        m_cuadroAnimacion = 1;          // piernas abiertas en el aire
        return;
    }

    m_tiempoDisparo -= dt;
    if (m_tiempoAterrizaje > 0.0) {
        m_tiempoAterrizaje -= dt;
        m_cuadroAnimacion = 0;
        return;
    }

    const double dx = objetivo.x() - m_posicion.x();
    const double distancia = std::abs(dx);
    double velocidadDeseada = 0.0;
    if (distancia < 260.0) {
        m_mirandoDerecha = dx >= 0.0;   // siempre encara a Donky (también al disparar)
        if (distancia > 70.0) {
            m_estado = Estado::Persiguiendo;
            velocidadDeseada = (dx > 0.0 ? 1.0 : -1.0) * VELOCIDAD_PERSECUCION;
        } else {
            m_estado = Estado::Disparando;
        }
    } else {
        // Patrulla: camina de un extremo a otro de la cubierta, gira y a veces se detiene a vigilar
        m_estado = Estado::Patrullando;
        if (m_tiempoPausa > 0.0) {
            m_tiempoPausa -= dt;
        } else if (m_direccionPatrulla < 0 && m_posicion.x() <= m_limiteIzquierdo + 1.0) {
            m_direccionPatrulla = 1;
            m_tiempoPausa = aleatorio(0.4, 1.0);
        } else if (m_direccionPatrulla > 0 && m_posicion.x() >= m_limiteDerecho - 1.0) {
            m_direccionPatrulla = -1;
            m_tiempoPausa = aleatorio(0.4, 1.0);
        } else {
            velocidadDeseada = m_direccionPatrulla * VELOCIDAD_PATRULLA;
            m_mirandoDerecha = m_direccionPatrulla > 0;
            if (QRandomGenerator::global()->bounded(1000) < 4)
                m_tiempoPausa = aleatorio(0.6, 1.4);
        }
    }

    const double paso = ACELERACION * dt;
    m_velocidadX += std::clamp(velocidadDeseada - m_velocidadX, -paso, paso);
    m_posicion.rx() += m_velocidadX * dt;
    if (m_posicion.x() < m_limiteIzquierdo) { m_posicion.setX(m_limiteIzquierdo); m_velocidadX = 0.0; }
    if (m_posicion.x() > m_limiteDerecho) { m_posicion.setX(m_limiteDerecho); m_velocidadX = 0.0; }

    // Animación: 0 quieto, 1-2 pasos, 3 apuntar, 4 fogonazo, 5 retroceso
    if (m_tiempoFogonazo > 0.0) {
        m_tiempoFogonazo = std::max(0.0, m_tiempoFogonazo - dt);
        m_cuadroAnimacion = (m_tiempoFogonazo > 0.12) ? 4 : 5;
    } else if (m_estado == Estado::Disparando) {
        m_cuadroAnimacion = 3;
    } else if (std::abs(m_velocidadX) > 5.0) {
        // la cadencia de los pasos depende de la velocidad real
        m_tiempoAnimacion += dt * std::max(0.6, std::abs(m_velocidadX) / VELOCIDAD_PERSECUCION);
        if (m_tiempoAnimacion >= 0.14) {
            m_tiempoAnimacion = 0.0;
            m_pasoAlterno = !m_pasoAlterno;
        }
        m_cuadroAnimacion = m_pasoAlterno ? 2 : 1;
    } else {
        m_tiempoAnimacion = 0.0;
        m_cuadroAnimacion = 0;
    }
}

void Soldado::configurarBarco(double superficie, double limiteIzquierdo, double limiteDerecho)
{
    m_superficie = superficie;
    m_limiteIzquierdo = limiteIzquierdo;
    m_limiteDerecho = limiteDerecho;
}

void Soldado::recibirDanio(int cantidad)
{
    if (!m_activo) return;
    m_vida -= cantidad;
    if (m_vida <= 0) {
        const bool enElAire = (m_estado == Estado::Cayendo);
        m_vida = 0; m_activo = false; m_estado = Estado::Muerto;
        m_tiempoMuerte = DURACION_MUERTE;
        m_velocidadX = enElAire ? 0.0 : (m_mirandoDerecha ? -150.0 : 150.0);
        m_velocidadY = enElAire ? 60.0 : -280.0;
        m_cuadroAnimacion = 5;
    }
}

bool Soldado::debeDisparar()
{
    if (!m_activo || m_estado != Estado::Disparando || m_tiempoDisparo > 0.0) return false;
    m_tiempoDisparo = 1.1;
    m_tiempoFogonazo = 0.24;
    m_cuadroAnimacion = 4;
    return true;
}

void Soldado::desplazar(double dx)
{
    if (m_activo && m_estado != Estado::Cayendo)
        m_posicion.rx() += dx;
}

void Soldado::caer()
{
    if (!m_activo || m_estado == Estado::Cayendo) return;
    m_estado = Estado::Cayendo;
    m_velocidadY = 0.0;
    m_superficie = 540.0;
}
