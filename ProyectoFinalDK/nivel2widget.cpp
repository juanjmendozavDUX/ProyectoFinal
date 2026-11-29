#include "nivel2widget.h"
#include "donygrafico.h"

#include <QBrush>
#include <QDir>
#include <QFile>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QKeyEvent>
#include <QPen>
#include <QRandomGenerator>
#include <QSoundEffect>
#include <QStandardPaths>
#include <QTimer>
#include <QTransform>
#include <QUrl>
#include <algorithm>
#include <cmath>

namespace {
// Mismo dibujo de soldado que en el nivel 1 (incluye la animación de derrota)
void pintarSoldado(QGraphicsPixmapItem* item, const Soldado& soldado, const QPixmap& hoja)
{
    item->setVisible(soldado.visible());
    if (!soldado.visible()) return;
    item->setPos(soldado.posicion());
    const int cuadro = soldado.cuadroAnimacion() % 6;
    QPixmap imagen = hoja.copy((cuadro % 3) * 20, (cuadro / 3) * 16, 20, 16)
                         .scaled(72, 58, Qt::KeepAspectRatio, Qt::FastTransformation);
    if (!soldado.mirandoDerecha())
        imagen = imagen.transformed(QTransform().scale(-1, 1));
    item->setPixmap(imagen);
    item->setTransformOriginPoint(36.0, 29.0);
    if (soldado.activo()) {
        item->setRotation(0.0);
        item->setOpacity(1.0);
    } else {
        const double t = soldado.progresoMuerte();
        item->setRotation((soldado.mirandoDerecha() ? -1.0 : 1.0) * 100.0 * t);
        item->setOpacity(1.0 - t * t);
    }
}
}

Nivel2Widget::Nivel2Widget(QWidget* parent)
    : QGraphicsView(parent),
    m_escena(new QGraphicsScene(this)),
    m_timer(new QTimer(this))
{
    setScene(m_escena);
    setFixedSize(960, 600);
    m_escena->setSceneRect(0, 0, 960, 560);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::StrongFocus);

    cargarSprites();
    prepararEfectosSonido();

    connect(m_timer, &QTimer::timeout, this, &Nivel2Widget::actualizarJuego);
}

void Nivel2Widget::cargarSprites()
{
    auto escalar = [](const QString& ruta, int w, int h) -> QPixmap {
        QPixmap pm(ruta);
        if (pm.isNull())
            return QPixmap();
        return pm.scaled(w, h, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    };

    m_sprites["banana"] = escalar(":/sprites/bananas.png", 38, 38);
    m_sprites["azucar"] = escalar(":/sprites/azucar.png", 38, 42);
    m_sprites["chile"] = escalar(":/sprites/chile.png", 36, 38);
    m_sprites["cascara"] = escalar(":/sprites/cascaras.png", 38, 26);
    m_sprites["barril"] = escalar(":/sprites/barril.png", 42, 46);
    m_jaguarSheet = QPixmap(":/sprites/jaguar.png");
    m_sprites["soldado"] = QPixmap(":/sprites/soldados.png");
}

QPixmap Nivel2Widget::obtenerSpriteJaguar() const
{
    if (m_jaguarSheet.isNull())
        return QPixmap();

    // La hoja jaguar.png tiene exactamente 3 columnas x 3 filas
    constexpr int cols = 3;
    constexpr int rows = 3;
    const int cw = m_jaguarSheet.width() / cols;
    const int ch = m_jaguarSheet.height() / rows;

    int col = 0;
    int fila = 0;

    if (m_jefe.vida <= 0) {
        // Fila 2, Col 2: Jaguar derrotado en el suelo
        fila = 2;
        col = 2;
    } else if (m_jefe.timerAturdido > 0.0) {
        // Fila 2, Col 1: Jaguar aturdido con chispas tras recibir un barrilazo
        fila = 2;
        col = 1;
    } else if (m_jefe.timerZarpazo > 0.0) {
        // Fila 1, Col 0: Zarpazo con garras cuando golpea a Donky
        fila = 1;
        col = 0;
    } else if (m_jefe.enAire) {
        // Fila 0, Col 2: Salto felino en el aire
        fila = 0;
        col = 2;
    } else if (m_jefe.ataqueActual == 1 && m_jefe.timerAtaque > (m_esDificil ? 1.1 : 2.2)) {
        // Fila 1, Col 2: Rugido cuando arroja cáscaras trampa
        fila = 1;
        col = 2;
    } else if (std::abs(m_jefe.vx) > 230.0) {
        // Fila 0, Col 1: Postura baja de embestida rápida
        fila = 0;
        col = 1;
    } else {
        // Alternar entre paso normal (0,0) y acecho (0,1) al caminar
        fila = 0;
        col = (m_jefe.cuadroAnim % 2 == 0) ? 0 : 1;
    }

    QPixmap frame = m_jaguarSheet.copy(col * cw, fila * ch, cw, ch)
                        .scaled(138, 102, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    // Los sprites originales de jaguar.png miran hacia la DERECHA; se voltean solo al mirar a la IZQUIERDA
    if (!m_jefe.mirandoDerecha)
        frame = frame.transformed(QTransform().scale(-1, 1));

    return frame;
}

void Nivel2Widget::prepararEfectosSonido()
{
    const QStringList sonidos = {
        ":/audio/salto.wav",
        ":/audio/golpe.wav",
        ":/audio/item.wav",
        ":/audio/lanzar.wav",
        ":/audio/resbalon.wav",
        ":/audio/disparo.wav",
        ":/audio/explosion.wav"
    };

    const QString carpeta = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                            + QDir::separator() + "DonkeyKongSFX";
    QDir().mkpath(carpeta);

    for (const QString& recurso : sonidos) {
        const QString nombre = recurso.section('/', -1);
        const QString destino = carpeta + QDir::separator() + nombre;
        if (!QFile::exists(destino))
            QFile::copy(recurso, destino);

        if (QFile::exists(destino)) {
            auto* efecto = new QSoundEffect(this);
            efecto->setSource(QUrl::fromLocalFile(destino));
            efecto->setVolume(0.45);
            m_efectos.insert(recurso, efecto);
        }
    }
}

void Nivel2Widget::reproducirEfecto(const QString& recursoWav)
{
    if (auto* efecto = m_efectos.value(recursoWav, nullptr))
        efecto->play();
}

void Nivel2Widget::iniciarNivel2(bool esDificil)
{
    m_esDificil = esDificil;
    m_puntaje = 0;
    m_tiempoImpulso = 0.0;
    m_tiempoResbalon = 0.0;
    m_timerConsumible = 0.0;
    m_timerCascara = 0.0;
    m_timerBarril = 0.0;
    m_timerSpawnSoldado = 1.2;

    m_objetos.clear();
    m_escena->clear();
    m_donyGrafico = nullptr;
    m_visualGolpe = nullptr;
    m_jefeItem = nullptr;
    for (int i = 0; i < MAX_SOLDADOS_N2; ++i) {
        m_soldados[i] = Soldado();
        m_soldadosItems[i] = nullptr;
    }

    QPixmap fondo(":/fondos/nivel2.jpg");
    fondo = fondo.scaled(960, 560, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_escena->setBackgroundBrush(QBrush(fondo));

    m_donky = std::make_unique<Donky>(QPointF(110.0, 420.0));
    m_donyGrafico = new DonyGrafico(m_donky.get());
    m_donyGrafico->setZValue(10);
    m_escena->addItem(m_donyGrafico);

    m_visualGolpe = m_escena->addRect(0, 0, 46, 54,
                                      QPen(QColor(255, 220, 80, 200), 2),
                                      QBrush(QColor(255, 180, 40, 90)));
    m_visualGolpe->setZValue(11);
    m_visualGolpe->setVisible(false);

    // Jefe Final: Jaguar Amazónico
    m_jefe = JefeJaguar{};
    m_jefe.vidaMax = m_esDificil ? 340 : 200;
    m_jefe.vida = m_jefe.vidaMax;
    m_jefe.vx = m_esDificil ? -215.0 : -140.0;
    m_jefe.timerAtaque = m_esDificil ? 1.45 : 2.5;

    const QPixmap pmInicial = obtenerSpriteJaguar();
    m_jefeItem = m_escena->addPixmap(pmInicial);
    m_jefeItem->setPos(m_jefe.pos.x(), 502.0 - pmInicial.height());
    m_jefeItem->setZValue(10);

    for (int i = 0; i < MAX_SOLDADOS_N2; ++i) {
        const QPixmap cuadroInicial = m_sprites["soldado"].copy(0, 0, 20, 16)
        .scaled(72, 58, Qt::KeepAspectRatio, Qt::FastTransformation);
        m_soldadosItems[i] = m_escena->addPixmap(cuadroInicial);
        m_soldadosItems[i]->setZValue(9);
        m_soldadosItems[i]->setVisible(false);
    }

    m_barraVidaFondo = m_escena->addRect(18, 16, 204, 20, QPen(Qt::white, 2), QBrush(QColor(40, 15, 15, 210)));
    m_barraVidaFondo->setZValue(20);
    m_barraVidaRelleno = m_escena->addRect(20, 18, 200, 16, Qt::NoPen, QBrush(QColor(65, 210, 95)));
    m_barraVidaRelleno->setZValue(21);

    m_barraJefeFondo = m_escena->addRect(710, 16, 232, 20, QPen(QColor(255, 215, 90), 2), QBrush(QColor(45, 12, 12, 220)));
    m_barraJefeFondo->setZValue(20);
    m_barraJefeRelleno = m_escena->addRect(712, 18, 228, 16, Qt::NoPen, QBrush(QColor(225, 65, 45)));
    m_barraJefeRelleno->setZValue(21);

    m_textoJefe = m_escena->addText("JEFE: JAGUAR DE LETICIA", QFont("Arial", 10, QFont::Bold));
    m_textoJefe->setDefaultTextColor(QColor(255, 220, 110));
    m_textoJefe->setPos(712, 38);
    m_textoJefe->setZValue(20);

    m_textoHUD = m_escena->addText("", QFont("Arial", 10, QFont::Bold));
    m_textoHUD->setDefaultTextColor(Qt::white);
    m_textoHUD->setPos(232, 16);
    m_textoHUD->setZValue(20);

    m_textoEstado = m_escena->addText("", QFont("Arial", 10, QFont::Bold));
    m_textoEstado->setDefaultTextColor(QColor(255, 235, 120));
    m_textoEstado->setPos(18, 42);
    m_textoEstado->setZValue(20);

    poblarObjetosIniciales();
    actualizarHUD();

    m_activo = true;
    m_timer->start(16);
    setFocus();
}

void Nivel2Widget::detenerNivel2()
{
    m_activo = false;
    m_timer->stop();
    if (m_donky)
        m_donky->detenerMovimiento();
}

void Nivel2Widget::agregarObjeto(std::unique_ptr<ObjetoJuego> objeto)
{
    if (!objeto)
        return;

    auto* item = m_escena->addPixmap(objeto->sprite());
    item->setPos(objeto->posicion());
    item->setZValue(8);

    ElementoObjeto elem;
    elem.objeto = std::move(objeto);
    elem.item = item;
    m_objetos.push_back(std::move(elem));
}

void Nivel2Widget::poblarObjetosIniciales()
{
    agregarObjeto(std::make_unique<Banana>(QPointF(260.0, 452.0), m_sprites["banana"], m_esDificil));
    agregarObjeto(std::make_unique<Barril>(QPointF(420.0, 456.0), m_sprites["barril"]));
    if (!m_esDificil)
        agregarObjeto(std::make_unique<Azucar>(QPointF(580.0, 448.0), m_sprites["azucar"], false));
    if (m_esDificil)
        agregarObjeto(std::make_unique<Cascara>(QPointF(340.0, 476.0), m_sprites["cascara"], true));
}

void Nivel2Widget::actualizarSpawns(double deltaTime)
{
    int consumiblesActivos = 0;
    int cascarasActivas = 0;
    int barrilesActivos = 0;

    for (const auto& elem : m_objetos) {
        if (!elem.objeto || !elem.objeto->estaViva())
            continue;
        const TipoObjeto t = elem.objeto->tipo();
        if (t == TipoObjeto::Banana || t == TipoObjeto::Azucar || t == TipoObjeto::Chile)
            ++consumiblesActivos;
        else if (t == TipoObjeto::Cascara)
            ++cascarasActivas;
        else if (t == TipoObjeto::Barril)
            ++barrilesActivos;
    }

    m_timerConsumible += deltaTime;
    const double cdConsumible = m_esDificil ? 9.5 : 4.5;
    const int maxConsumibles = m_esDificil ? 1 : 3;
    if (consumiblesActivos < maxConsumibles && m_timerConsumible >= cdConsumible) {
        m_timerConsumible = 0.0;
        const double xRand = 110.0 + QRandomGenerator::global()->bounded(740);
        const int tipoRand = QRandomGenerator::global()->bounded(3);
        if (tipoRand == 0)
            agregarObjeto(std::make_unique<Banana>(QPointF(xRand, 452.0), m_sprites["banana"], m_esDificil));
        else if (tipoRand == 1)
            agregarObjeto(std::make_unique<Azucar>(QPointF(xRand, 448.0), m_sprites["azucar"], m_esDificil));
        else
            agregarObjeto(std::make_unique<Chile>(QPointF(xRand, 452.0), m_sprites["chile"], m_esDificil));
    }

    m_timerCascara += deltaTime;
    const double cdCascara = m_esDificil ? 5.2 : 11.0;
    const int maxCascaras = m_esDificil ? 2 : 1;
    if (cascarasActivas < maxCascaras && m_timerCascara >= cdCascara) {
        m_timerCascara = 0.0;
        const double xRand = 130.0 + QRandomGenerator::global()->bounded(700);
        agregarObjeto(std::make_unique<Cascara>(QPointF(xRand, 476.0), m_sprites["cascara"], m_esDificil));
    }

    m_timerBarril += deltaTime;
    const double cdBarril = m_esDificil ? 6.0 : 4.2;
    if (barrilesActivos < 2 && m_timerBarril >= cdBarril) {
        m_timerBarril = 0.0;
        const double xRand = 140.0 + QRandomGenerator::global()->bounded(680);
        agregarObjeto(std::make_unique<Barril>(QPointF(xRand, 456.0), m_sprites["barril"]));
    }
}

void Nivel2Widget::actualizarJefe(double deltaTime)
{
    if (!m_donky || m_jefe.vida <= 0)
        return;

    if (m_jefe.timerInvulnerable > 0.0)
        m_jefe.timerInvulnerable = std::max(0.0, m_jefe.timerInvulnerable - deltaTime);

    if (m_jefe.timerZarpazo > 0.0)
        m_jefe.timerZarpazo = std::max(0.0, m_jefe.timerZarpazo - deltaTime);

    m_jefe.timerAnim += deltaTime;
    if (m_jefe.timerAnim >= 0.14) {
        m_jefe.timerAnim = 0.0;
        ++m_jefe.cuadroAnim;
    }

    if (m_jefe.timerAturdido > 0.0) {
        m_jefe.timerAturdido = std::max(0.0, m_jefe.timerAturdido - deltaTime);
        if (m_jefeItem) {
            const QPixmap pm = obtenerSpriteJaguar();
            m_jefeItem->setPixmap(pm);
            m_jefeItem->setPos(m_jefe.pos.x(), 502.0 - pm.height());
            m_jefeItem->setOpacity(0.75);
        }
        return;
    }

    const double dx = m_donky->posicion().x() - m_jefe.pos.x();
    m_jefe.mirandoDerecha = (dx > 0.0);

    m_jefe.timerAtaque -= deltaTime;
    if (m_jefe.timerAtaque <= 0.0) {
        m_jefe.ataqueActual = (m_jefe.ataqueActual + 1) % 3;
        m_jefe.timerAtaque = m_esDificil ? 1.55 : 2.8;

        if (m_jefe.ataqueActual == 0) {
            // Embestida rápida hacia Donky
            const double velEmbestida = m_esDificil ? 410.0 : 255.0;
            m_jefe.vx = m_jefe.mirandoDerecha ? velEmbestida : -velEmbestida;
        } else if (m_jefe.ataqueActual == 1) {
            // Lanza cáscaras trampa en el camino de Donky
            const double xTrampa = std::clamp(m_donky->posicion().x() + (m_jefe.mirandoDerecha ? 55.0 : -55.0), 80.0, 860.0);
            agregarObjeto(std::make_unique<Cascara>(QPointF(xTrampa, 476.0), m_sprites["cascara"], m_esDificil));
            reproducirEfecto(":/audio/lanzar.wav");
        } else if (m_jefe.ataqueActual == 2 && !m_jefe.enAire) {
            // Salto felino hacia Donky
            m_jefe.enAire = true;
            m_jefe.vy = m_esDificil ? -540.0 : -470.0;
            m_jefe.vx = m_jefe.mirandoDerecha ? (m_esDificil ? 310.0 : 210.0) : (m_esDificil ? -310.0 : -210.0);
            const double xBarril = 160.0 + QRandomGenerator::global()->bounded(640);
            agregarObjeto(std::make_unique<Barril>(QPointF(xBarril, 456.0), m_sprites["barril"]));
            reproducirEfecto(":/audio/salto.wav");
        }
    }

    m_jefe.pos.rx() += m_jefe.vx * deltaTime;
    if (m_jefe.pos.x() < 35.0) {
        m_jefe.pos.setX(35.0);
        m_jefe.vx = std::abs(m_jefe.vx);
    } else if (m_jefe.pos.x() > 805.0) {
        m_jefe.pos.setX(805.0);
        m_jefe.vx = -std::abs(m_jefe.vx);
    }

    const double velBase = m_esDificil ? 210.0 : 125.0;
    if (std::abs(m_jefe.vx) > velBase)
        m_jefe.vx *= 0.988;

    if (m_jefe.enAire) {
        m_jefe.vy += 1020.0 * deltaTime;
        m_jefe.pos.ry() += m_jefe.vy * deltaTime;
        if (m_jefe.pos.y() >= 412.0) {
            m_jefe.pos.setY(412.0);
            m_jefe.vy = 0.0;
            m_jefe.enAire = false;
            reproducirEfecto(":/audio/explosion.wav");
        }
    }

    if (m_jefeItem) {
        const QPixmap pm = obtenerSpriteJaguar();
        m_jefeItem->setPixmap(pm);
        const double yVisual = m_jefe.enAire ? m_jefe.pos.y() : (502.0 - pm.height());
        m_jefeItem->setPos(m_jefe.pos.x(), yVisual);
        m_jefeItem->setOpacity(m_jefe.timerInvulnerable > 0.0 ? 0.55 : 1.0);
    }
}

void Nivel2Widget::actualizarSoldadosRefuerzo(double deltaTime)
{
    if (!m_esDificil || !m_donky || m_jefe.vida <= 0)
        return;

    m_timerSpawnSoldado += deltaTime;
    if (m_timerSpawnSoldado >= 4.2) {
        m_timerSpawnSoldado = 0.0;
        for (int i = 0; i < MAX_SOLDADOS_N2; ++i) {
            if (!m_soldados[i].activo()) {
                const bool desdeIzquierda = (QRandomGenerator::global()->bounded(2) == 0);
                m_soldados[i].activar(QPointF(desdeIzquierda ? 25.0 : 880.0, 440.0));
                m_soldados[i].configurarBarco(440.0, 20.0, 890.0);
                break;
            }
        }
    }

    const QRectF rectAtaque = m_donky->rectanguloAtaque();
    const bool atacando = m_donky->estaAtacando();

    for (int i = 0; i < MAX_SOLDADOS_N2; ++i) {
        if (!m_soldados[i].activo()) {
            m_soldados[i].actualizar(deltaTime, m_donky->posicion());   // animación de derrota
            if (m_soldadosItems[i])
                pintarSoldado(m_soldadosItems[i], m_soldados[i], m_sprites["soldado"]);
            continue;
        }

        m_soldados[i].actualizar(deltaTime, m_donky->posicion());
        if (m_soldados[i].debeDisparar()) {
            m_donky->recibirDanio(14);
            reproducirEfecto(":/audio/disparo.wav");
        }

        if (atacando && rectAtaque.intersects(m_soldados[i].rectangulo())) {
            m_soldados[i].recibirDanio(50);
            reproducirEfecto(":/audio/golpe.wav");
            if (!m_soldados[i].activo())
                m_puntaje += 100;
        }

        if (m_soldadosItems[i])
            pintarSoldado(m_soldadosItems[i], m_soldados[i], m_sprites["soldado"]);
    }
}

void Nivel2Widget::soltarRecompensaBarril(const QPointF& posicion)
{
    const double x = std::clamp(posicion.x(), 80.0, 840.0);
    const int premio = QRandomGenerator::global()->bounded(3);
    if (premio == 0)
        agregarObjeto(std::make_unique<Banana>(QPointF(x, 452.0), m_sprites["banana"], m_esDificil));
    else if (premio == 1)
        agregarObjeto(std::make_unique<Azucar>(QPointF(x, 448.0), m_sprites["azucar"], m_esDificil));
    else
        agregarObjeto(std::make_unique<Chile>(QPointF(x, 452.0), m_sprites["chile"], m_esDificil));
}

void Nivel2Widget::procesarInteracciones()
{
    if (!m_donky)
        return;

    const QRectF rectDonky = m_donky->rectanguloColision();
    const QRectF rectAtaque = m_donky->rectanguloAtaque();
    const bool atacando = m_donky->estaAtacando();
    const QRectF rectJefe(m_jefe.pos.x() + 14.0, m_jefe.pos.y() + 14.0, 100.0, 70.0);

    // Golpe cuerpo a cuerpo de Donky al Jaguar
    if (m_jefe.vida > 0 && atacando && rectAtaque.intersects(rectJefe) && m_jefe.timerInvulnerable <= 0.0) {
        m_jefe.vida = std::max(0, m_jefe.vida - (m_esDificil ? 15 : 22));
        m_jefe.timerInvulnerable = 0.55;
        m_puntaje += 80;
        reproducirEfecto(":/audio/golpe.wav");
    }

    // Si el Jaguar golpea a Donky (y Donky no era invulnerable), el Jaguar ROBA VIDA y se cura
    if (m_jefe.vida > 0 && m_jefe.timerAturdido <= 0.0 && !m_donky->esInvulnerable() && rectDonky.intersects(rectJefe)) {
        m_donky->recibirDanio(m_esDificil ? 28 : 16);
        const int roboVida = m_esDificil ? 28 : 14;
        m_jefe.vida = std::min(m_jefe.vidaMax, m_jefe.vida + roboVida);
        m_jefe.timerZarpazo = 0.45;
        reproducirEfecto(":/audio/golpe.wav");
    }

    for (auto& elem : m_objetos) {
        ObjetoJuego* obj = elem.objeto.get();
        if (!obj || !obj->estaViva())
            continue;

        const QRectF rectObj = obj->rectanguloColision();

        if (obj->tipo() == TipoObjeto::Barril) {
            auto* barril = static_cast<Barril*>(obj);
            if (!barril->fueLanzado() && atacando && rectObj.intersects(rectAtaque)) {
                const double dir = m_donky->mirandoDerecha() ? 1.0 : -1.0;
                barril->lanzar(dir * 450.0, -320.0);
                m_puntaje += barril->puntos();
                reproducirEfecto(":/audio/lanzar.wav");
            } else if (barril->fueLanzado() && m_jefe.vida > 0 && rectObj.intersects(rectJefe)) {
                m_jefe.vida = std::max(0, m_jefe.vida - (m_esDificil ? 38 : 48));
                m_jefe.timerInvulnerable = 0.4;
                m_jefe.timerAturdido = m_esDificil ? 1.25 : 1.75;
                m_puntaje += 200;
                barril->eliminar();
                reproducirEfecto(":/audio/explosion.wav");
            }
            continue;
        }

        if (obj->tipo() == TipoObjeto::Cascara) {
            auto* cascara = static_cast<Cascara*>(obj);
            if (atacando && rectObj.intersects(rectAtaque)) {
                m_puntaje += cascara->puntos();
                cascara->eliminar();
                reproducirEfecto(":/audio/golpe.wav");
            } else if (rectObj.intersects(rectDonky)) {
                m_tiempoResbalon = cascara->duracionResbalon();
                cascara->eliminar();
                reproducirEfecto(":/audio/resbalon.wav");
            }
            continue;
        }

        if (rectObj.intersects(rectDonky)) {
            m_puntaje += obj->puntos();

            if (obj->tipo() == TipoObjeto::Banana) {
                auto* banana = static_cast<Banana*>(obj);
                m_donky->curar(banana->curacion());
            } else if (obj->tipo() == TipoObjeto::Azucar) {
                auto* azucar = static_cast<Azucar*>(obj);
                m_tiempoImpulso = azucar->duracionImpulso();
            } else if (obj->tipo() == TipoObjeto::Chile) {
                auto* chile = static_cast<Chile*>(obj);
                m_donky->curar(chile->curacionExtra());
                m_tiempoImpulso = m_esDificil ? 3.0 : 5.0;
            }

            obj->eliminar();
            reproducirEfecto(":/audio/item.wav");
        }
    }
}

void Nivel2Widget::sincronizarGraficos()
{
    std::vector<QPointF> puntosRecompensa;

    for (auto& elem : m_objetos) {
        if (!elem.objeto || !elem.item)
            continue;

        if (!elem.objeto->estaViva()) {
            if (elem.objeto->tipo() == TipoObjeto::Barril) {
                auto* barril = static_cast<Barril*>(elem.objeto.get());
                if (barril->debeSoltarRecompensa()) {
                    puntosRecompensa.push_back(barril->posicion());
                    reproducirEfecto(":/audio/golpe.wav");
                }
            }
            m_escena->removeItem(elem.item);
            delete elem.item;
            elem.item = nullptr;
            continue;
        }

        elem.item->setPos(elem.objeto->posicion());
    }

    m_objetos.erase(
        std::remove_if(m_objetos.begin(), m_objetos.end(),
                       [](const ElementoObjeto& e) { return !e.objeto || !e.objeto->estaViva(); }),
        m_objetos.end());

    for (const QPointF& pos : puntosRecompensa)
        soltarRecompensaBarril(pos);
}

void Nivel2Widget::actualizarHUD()
{
    if (!m_donky || !m_textoHUD || !m_barraVidaRelleno)
        return;

    const double ratio = static_cast<double>(m_donky->vida()) / m_donky->vidaMaxima();
    m_barraVidaRelleno->setRect(20, 18, 200.0 * ratio, 16);

    if (ratio > 0.5)
        m_barraVidaRelleno->setBrush(QBrush(QColor(65, 210, 95)));
    else if (ratio > 0.25)
        m_barraVidaRelleno->setBrush(QBrush(QColor(245, 195, 50)));
    else
        m_barraVidaRelleno->setBrush(QBrush(QColor(225, 55, 55)));

    if (m_barraJefeRelleno && m_jefe.vidaMax > 0) {
        const double ratioJefe = static_cast<double>(m_jefe.vida) / m_jefe.vidaMax;
        m_barraJefeRelleno->setRect(712, 18, 228.0 * ratioJefe, 16);
    }

    const QString modo = m_esDificil ? "DIFÍCIL (+SOLDADOS)" : "FÁCIL";
    m_textoHUD->setPlainText(
        QString("DK: %1/%2  |  PTS: %3  |  %4")
            .arg(m_donky->vida())
            .arg(m_donky->vidaMaxima())
            .arg(m_puntaje)
            .arg(modo));

    QString estado = "¡Cuidado! Si el Jaguar te golpea se cura. Lánzale barriles (F/X)  |  ESC: Menú";
    if (m_jefe.timerAturdido > 0.0)
        estado = QString("¡JAGUAR ATURDIDO! Aprovecha para golpearlo (%1s)").arg(m_jefe.timerAturdido, 0, 'f', 1);
    else if (m_tiempoImpulso > 0.0)
        estado = QString("¡IMPULSO DE AZÚCAR/CHILE ACTIVO! (%1s)").arg(m_tiempoImpulso, 0, 'f', 1);
    else if (m_tiempoResbalon > 0.0)
        estado = QString("¡Resbalón con cáscara del Jaguar! (%1s)").arg(m_tiempoResbalon, 0, 'f', 1);

    if (m_textoEstado)
        m_textoEstado->setPlainText(estado);
}

void Nivel2Widget::actualizarJuego()
{
    if (!m_activo || !m_donky)
        return;

    constexpr double dt = 0.016;

    if (m_tiempoImpulso > 0.0)
        m_tiempoImpulso = std::max(0.0, m_tiempoImpulso - dt);
    if (m_tiempoResbalon > 0.0)
        m_tiempoResbalon = std::max(0.0, m_tiempoResbalon - dt);

    const double paso = (m_tiempoImpulso > 0.0) ? dt * 1.45 : (m_tiempoResbalon > 0.0 ? dt * 0.55 : dt);
    m_donky->actualizar(paso);

    actualizarSpawns(dt);
    actualizarJefe(dt);
    actualizarSoldadosRefuerzo(dt);

    for (auto& elem : m_objetos) {
        if (elem.objeto && elem.objeto->estaViva())
            elem.objeto->actualizar(dt);
    }

    procesarInteracciones();
    sincronizarGraficos();

    if (m_donyGrafico)
        m_donyGrafico->actualizarVista();

    if (m_visualGolpe) {
        if (m_donky->estaAtacando()) {
            m_visualGolpe->setRect(m_donky->rectanguloAtaque());
            m_visualGolpe->setVisible(true);
        } else {
            m_visualGolpe->setVisible(false);
        }
    }

    actualizarHUD();

    if (!m_donky->estaVivo()) {
        detenerNivel2();
        emit jugadorDerrotado();
        return;
    }

    if (m_jefe.vida <= 0) {
        detenerNivel2();
        emit nivel2Completado();
        return;
    }
}

void Nivel2Widget::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        detenerNivel2();
        emit regresarAlMenu();
        return;
    }

    if (!m_donky || event->isAutoRepeat())
        return;

    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_A) {
        m_donky->moverIzquierda();
    } else if (event->key() == Qt::Key_Right || event->key() == Qt::Key_D) {
        m_donky->moverDerecha();
    } else if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Up) {
        if (!m_donky->estaSaltando())
            reproducirEfecto(":/audio/salto.wav");
        m_donky->saltar();
    } else if (event->key() == Qt::Key_F || event->key() == Qt::Key_X) {
        if (!m_donky->estaAtacando())
            reproducirEfecto(":/audio/golpe.wav");
        m_donky->atacar();
    }
}

void Nivel2Widget::keyReleaseEvent(QKeyEvent* event)
{
    if (!m_donky || event->isAutoRepeat())
        return;

    if (event->key() == Qt::Key_Left || event->key() == Qt::Key_A)
        m_donky->detenerIzquierda();
    else if (event->key() == Qt::Key_Right || event->key() == Qt::Key_D)
        m_donky->detenerDerecha();
}