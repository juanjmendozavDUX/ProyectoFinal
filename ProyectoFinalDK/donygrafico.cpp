#include "donygrafico.h"
#include <QTransform>

DonyGrafico::DonyGrafico(Donky* donky)
    : m_donky(donky),
    m_spriteSheet(":/sprites/DKsprites.png")
{
    setTransformationMode(Qt::FastTransformation);
    setPixmap(frame(10, 0).scaled(82, 78, Qt::KeepAspectRatio, Qt::FastTransformation));
    if (m_donky)
        setPos(m_donky->posicion());
}

QPixmap DonyGrafico::frame(int fila, int columna) const
{
    if (m_spriteSheet.isNull())
        return {};
    const int filas = m_spriteSheet.height() / m_altoCuadro;
    const int columnas = m_spriteSheet.width() / m_anchoCuadro;
    const int filaSegura = filas > 0 ? (fila % filas) : 0;
    const int colSegura = columnas > 0 ? (columna % columnas) : 0;
    return m_spriteSheet.copy(colSegura * m_anchoCuadro,
                              filaSegura * m_altoCuadro,
                              m_anchoCuadro,
                              m_altoCuadro);
}

void DonyGrafico::actualizarVista()
{
    if (!m_donky)
        return;

    setPos(m_donky->posicion());

    int columna = 0;
    if (m_donky->estaAtacando()) {
        columna = 5 + (m_donky->cuadroAnimacion() % 2);
    } else if (m_donky->estaSaltando()) {
        columna = 4;
    } else if (m_donky->cuadroAnimacion() > 0) {
        columna = m_donky->cuadroAnimacion() % 4;
    }

    QPixmap sprite = frame(10, columna)
                         .scaled(82, 78, Qt::KeepAspectRatio, Qt::FastTransformation);

    if (!m_donky->mirandoDerecha())
        sprite = sprite.transformed(QTransform().scale(-1, 1));

    setOpacity(m_donky->esInvulnerable() ? 0.55 : 1.0);
    setPixmap(sprite);
}