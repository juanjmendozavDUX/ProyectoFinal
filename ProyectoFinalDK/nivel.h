#pragma once

#include "donky.h"
#include "barco.h"
#include "avion.h"
#include "soldado_enemigo.h"
#include "pirana.h"
#include "liana.h"
#include "bomba.h"

constexpr int MAX_BARCOS = 5;
constexpr int MAX_AVIONES = 3;
constexpr int MAX_SOLDADOS = 8;
constexpr int MAX_PIRANAS = 5;
constexpr int MAX_LIANAS = 3;
constexpr int MAX_BOMBAS = 6;
constexpr int MAX_BANANAS = 3;     // bananas curativas en el aire (se alcanzan con las lianas)

class Nivel
{
public:
    Nivel();
    void cargarNivelDonky(bool dificil = false);
    void actualizar(double deltaTime);

    Donky* donky() { return &m_donky; }
    const Barco* barcos() const { return m_barcos; }
    const Avion* aviones() const { return m_aviones; }
    const Soldado* soldados() const { return m_soldados; }
    const Pirana* piranas() const { return m_piranas; }
    const Liana* lianas() const { return m_lianas; }
    const Bomba* bombas() const { return m_bombas; }
    bool bananaActiva(int i) const { return m_bananas[i].activa; }
    QPointF posicionBanana(int i) const { return m_bananas[i].posicion; }
    bool bananaPorDesaparecer(int i) const { return m_bananas[i].vida < 2.0; }
    int bananasRecogidas() const { return m_bananasRecogidas; }
    QPointF ultimaBananaRecogida() const { return m_ultimaBanana; }
    int curacionBanana() const { return m_dificil ? 15 : 25; }
    int soldadosDerrotados() const { return m_soldadosDerrotados; }
    int metaSoldados() const { return m_metaSoldados; }
    bool nivelCompletado() const { return m_soldadosDerrotados >= m_metaSoldados; }

private:
    void actualizarSoporteYAgua();
    void lanzarSoldadoDisponible(const QPointF& posicion);
    void lanzarBombaDisponible(const QPointF& posicion, double velocidadX);
    bool hayBarcoCercaDebajo(const QRectF& avion) const;
    void actualizarBananas(double dt);
    void aparecerBanana(int i);

    struct BananaAire {
        bool activa = false;
        int punto = -1;          // índice del punto de aparición
        double vida = 0.0;       // segundos antes de desaparecer
        double espera = 0.0;     // segundos para volver a aparecer
        double fase = 0.0;       // flotación
        QPointF posicion;
    };

    Donky m_donky;
    Barco m_barcos[MAX_BARCOS];
    Avion m_aviones[MAX_AVIONES];
    Soldado m_soldados[MAX_SOLDADOS];
    Pirana m_piranas[MAX_PIRANAS];
    Liana m_lianas[MAX_LIANAS];
    Bomba m_bombas[MAX_BOMBAS];
    double m_tiempo;
    double m_tiempoPiranhas;
    BananaAire m_bananas[MAX_BANANAS];
    int m_bananasRecogidas = 0;
    QPointF m_ultimaBanana;
    int m_soldadosDerrotados = 0;
    int m_metaSoldados = 6;
    bool m_dificil;
};