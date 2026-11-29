#pragma once

#include <QGraphicsView>
#include <QHash>
#include <memory>
#include <vector>

#include "donky.h"
#include "objetos.h"
#include "soldado_enemigo.h"

class QGraphicsPixmapItem;
class QGraphicsRectItem;
class QGraphicsScene;
class QGraphicsTextItem;
class QKeyEvent;
class QSoundEffect;
class QTimer;
class DonyGrafico;

class Nivel2Widget final : public QGraphicsView
{
    Q_OBJECT
public:
    explicit Nivel2Widget(QWidget* parent = nullptr);
    void iniciarNivel2(bool esDificil = false);
    void detenerNivel2();

signals:
    void regresarAlMenu();
    void nivel2Completado();
    void jugadorDerrotado();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private slots:
    void actualizarJuego();

private:
    struct ElementoObjeto {
        std::unique_ptr<ObjetoJuego> objeto;
        QGraphicsPixmapItem* item = nullptr;
    };

    struct JefeJaguar {
        QPointF pos{730.0, 412.0};
        double vx = -215.0;
        double vy = 0.0;
        int vida = 220;
        int vidaMax = 220;
        bool mirandoDerecha = false;
        bool enAire = false;
        int ataqueActual = 0;
        double timerAtaque = 1.8;
        double timerInvulnerable = 0.0;
        double timerAturdido = 0.0;
        double timerZarpazo = 0.0;
        int cuadroAnim = 0;
        double timerAnim = 0.0;
    };

    void cargarSprites();
    void prepararEfectosSonido();
    void reproducirEfecto(const QString& recursoWav);
    void agregarObjeto(std::unique_ptr<ObjetoJuego> objeto);
    void poblarObjetosIniciales();
    void actualizarSpawns(double deltaTime);
    void actualizarJefe(double deltaTime);
    QPixmap obtenerSpriteJaguar() const;
    void actualizarSoldadosRefuerzo(double deltaTime);
    void soltarRecompensaBarril(const QPointF& posicion);
    void procesarInteracciones();
    void sincronizarGraficos();
    void actualizarHUD();

    QGraphicsScene* m_escena = nullptr;
    QGraphicsTextItem* m_textoHUD = nullptr;
    QGraphicsTextItem* m_textoEstado = nullptr;
    QGraphicsRectItem* m_barraVidaFondo = nullptr;
    QGraphicsRectItem* m_barraVidaRelleno = nullptr;
    QGraphicsRectItem* m_barraJefeFondo = nullptr;
    QGraphicsRectItem* m_barraJefeRelleno = nullptr;
    QGraphicsTextItem* m_textoJefe = nullptr;
    QGraphicsRectItem* m_visualGolpe = nullptr;

    QTimer* m_timer = nullptr;
    std::unique_ptr<Donky> m_donky;
    DonyGrafico* m_donyGrafico = nullptr;
    std::vector<ElementoObjeto> m_objetos;

    JefeJaguar m_jefe;
    QGraphicsPixmapItem* m_jefeItem = nullptr;
    QPixmap m_jaguarSheet;

    static constexpr int MAX_SOLDADOS_N2 = 4;
    Soldado m_soldados[MAX_SOLDADOS_N2];
    QGraphicsPixmapItem* m_soldadosItems[MAX_SOLDADOS_N2]{};
    double m_timerSpawnSoldado = 0.0;

    QHash<QString, QPixmap> m_sprites;
    QHash<QString, QSoundEffect*> m_efectos;

    bool m_activo = false;
    bool m_esDificil = false;
    int m_puntaje = 0;
    double m_tiempoImpulso = 0.0;
    double m_tiempoResbalon = 0.0;

    double m_timerConsumible = 0.0;
    double m_timerCascara = 0.0;
    double m_timerBarril = 0.0;
};