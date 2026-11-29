#include "mainwindow.h"
#include "gamewidget.h"
#include "nivel2widget.h"

#include <QAudioOutput>
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMediaPlayer>
#include <QMovie>
#include <QPixmap>
#include <QPushButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QVideoWidget>

namespace {
QPushButton* crearZonaClic(QWidget* parent)
{
    auto* boton = new QPushButton("", parent);
    boton->setFlat(true);
    boton->setCursor(Qt::PointingHandCursor);
    // NoFocus evita que el botón robe las flechas ↑/↓ del teclado a MainWindow
    boton->setFocusPolicy(Qt::NoFocus);
    boton->setStyleSheet("QPushButton{background:transparent;border:none;}");
    return boton;
}

QPushButton* crearBotonRetro(const QString& texto, QWidget* parent)
{
    auto* boton = new QPushButton(texto, parent);
    boton->setMinimumHeight(44);
    boton->setFocusPolicy(Qt::StrongFocus);
    boton->setStyleSheet(
        "QPushButton{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #2a3a8c,stop:1 #141d52);"
        "color:#e8cf6a;border:3px solid #8f9ab3;border-radius:9px;"
        "font-family:'Arial Black','Arial';font-size:15px;font-weight:900;padding:6px 14px;}"
        "QPushButton:hover{border-color:#d9e0ee;}"
        "QPushButton:focus{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #3c55c4,stop:1 #1c2a78);"
        "color:#ffe14d;border:3px solid #ffd93b;}"
        );
    return boton;
}

// Botón visible del menú principal, con el mismo estilo de los botones de "Selecciona dificultad"
QPushButton* crearBotonMenu(const QString& texto, QWidget* parent)
{
    auto* boton = new QPushButton(texto, parent);
    boton->setCursor(Qt::PointingHandCursor);
    // NoFocus: las flechas del teclado las sigue manejando MainWindow
    boton->setFocusPolicy(Qt::NoFocus);
    boton->setStyleSheet(
        "QPushButton{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #2a3a8c,stop:1 #141d52);"
        "color:#e8cf6a;border:3px solid #8f9ab3;border-radius:9px;"
        "font-family:'Arial Black','Arial';font-size:22px;font-weight:900;letter-spacing:2px;}"
        "QPushButton:hover{border-color:#d9e0ee;}"
        "QPushButton[seleccionado=\"true\"]{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #3c55c4,stop:1 #1c2a78);"
        "color:#ffe14d;border:3px solid #ffd93b;}");
    return boton;
}

void marcarSeleccion(QPushButton* boton, bool seleccionado)
{
    if (!boton) return;
    boton->setProperty("seleccionado", seleccionado);
    boton->style()->unpolish(boton);
    boton->style()->polish(boton);
}

QLabel* crearFlechaSelector(QWidget* parent)
{
    auto* flecha = new QLabel("▶", parent);
    flecha->setAlignment(Qt::AlignCenter);
    flecha->setAttribute(Qt::WA_TransparentForMouseEvents);
    flecha->setStyleSheet(
        "color:#ffd93b;background:transparent;border:none;"
        "font-size:34px;font-weight:900;");
    return flecha;
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
    m_paginas(new QStackedWidget(this)),
    m_prueba(new GameWidget(this)),
    m_nivel2(new Nivel2Widget(this)),
    m_musica(new QMediaPlayer(this)),
    m_audio(new QAudioOutput(this)),
    m_reproductorVideo(new QMediaPlayer(this)),
    m_audioVideo(new QAudioOutput(this)),
    m_videoWidget(new QVideoWidget(this))
{
    setWindowTitle("Donkey Kong: Defensa del Amazonas");
    setFixedSize(960, 600);
    setCentralWidget(m_paginas);

    m_audio->setVolume(0.5);
    m_musica->setAudioOutput(m_audio);
    connect(m_musica, &QMediaPlayer::errorOccurred, this,
            [](QMediaPlayer::Error error, const QString& mensaje) {
                qWarning() << "Error de musica:" << error << mensaje;
            });

    m_audioVideo->setVolume(0.85);
    m_reproductorVideo->setAudioOutput(m_audioVideo);
    m_reproductorVideo->setVideoOutput(m_videoWidget);
    connect(m_reproductorVideo, &QMediaPlayer::mediaStatusChanged, this,
            [this](QMediaPlayer::MediaStatus estado) {
                if (estado == QMediaPlayer::EndOfMedia)
                    finalizarVideoActual();
            });
    connect(m_reproductorVideo, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error error, const QString& mensaje) {
                qWarning() << "Error de video:" << error << mensaje;
                finalizarVideoActual();
            });

    m_menu = crearMenu();
    m_dificultad = crearDificultad();
    m_comoJugar = crearComoJugar();
    m_paginaVideo = crearPaginaVideo();
    m_victoria = crearResultado(true);
    m_derrota = crearResultado(false);

    m_paginas->addWidget(m_menu);
    m_paginas->addWidget(m_dificultad);
    m_paginas->addWidget(m_comoJugar);
    m_paginas->addWidget(m_paginaVideo);
    m_paginas->addWidget(m_prueba);
    m_paginas->addWidget(m_nivel2);
    m_paginas->addWidget(m_victoria);
    m_paginas->addWidget(m_derrota);

    // Conexiones Nivel 1 -> Video Intro Nivel 2 -> Nivel 2
    connect(m_prueba, &GameWidget::regresarAlMenu, this, [this] {
        m_paginas->setCurrentWidget(m_menu);
        enfocarMenu(0);
        reproducirMusica(":/audio/selva.mp3");
    });
    connect(m_prueba, &GameWidget::nivelCompletado, this, [this] {
        reproducirVideoTransicion(":/videos/intro_nivel2.mp4", [this] {
            iniciarNivel2();
        });
    });
    connect(m_prueba, &GameWidget::jugadorDerrotado, this, &MainWindow::mostrarDerrota);

    // Conexiones Nivel 2 -> Video Final -> Victoria
    connect(m_nivel2, &Nivel2Widget::regresarAlMenu, this, [this] {
        m_paginas->setCurrentWidget(m_menu);
        enfocarMenu(0);
        reproducirMusica(":/audio/selva.mp3");
    });
    connect(m_nivel2, &Nivel2Widget::nivel2Completado, this, [this] {
        reproducirVideoTransicion(":/videos/final_juego.mp4", [this] {
            mostrarVictoria();
        });
    });
    connect(m_nivel2, &Nivel2Widget::jugadorDerrotado, this, &MainWindow::mostrarDerrota);

    m_paginas->setCurrentWidget(m_menu);
    enfocarMenu(0);
    reproducirMusica(":/audio/selva.mp3");
}

QWidget* MainWindow::crearMenu()
{
    auto* pagina = new QWidget(this);
    pagina->setObjectName("paginaMenu");
    pagina->setStyleSheet("#paginaMenu{background:#0d1f19;}");

    // El GIF es 16:9 y la ventana 16:10: se escala por alto y se recortan los lados (antes se estiraba)
    m_fondoAnimado = new QLabel(pagina);
    m_fondoAnimado->setGeometry(-53, 0, 1067, 600);
    m_fondoAnimado->setScaledContents(true);
    m_fondoAnimado->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_movie = new QMovie(":/fondos/menu.gif", QByteArray(), m_fondoAnimado);
    m_movie->setScaledSize(QSize(1067, 600));
    m_fondoAnimado->setMovie(m_movie);
    m_movie->start();

    // Franja inferior oscura: tapa el texto que venía dibujado en el GIF y da lugar a los botones reales
    auto* franja = new QLabel(pagina);
    franja->setGeometry(0, 456, 960, 144);
    franja->setAttribute(Qt::WA_TransparentForMouseEvents);
    franja->setStyleSheet(
        "background:qlineargradient(x1:0,y1:0,x2:0,y2:1,"
        "stop:0 rgba(4,8,30,0),stop:0.17 rgba(4,8,30,255),stop:1 rgba(2,4,18,255));");

    auto* linea = new QLabel(pagina);
    linea->setGeometry(180, 476, 600, 2);
    linea->setAttribute(Qt::WA_TransparentForMouseEvents);
    linea->setStyleSheet(
        "background:qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "stop:0 rgba(255,217,59,0),stop:0.5 rgba(255,217,59,210),stop:1 rgba(255,217,59,0));");

    m_jugar = crearBotonMenu("JUGAR", pagina);
    m_jugar->setGeometry(250, 488, 180, 56);

    m_salir = crearBotonMenu("SALIR", pagina);
    m_salir->setGeometry(530, 488, 180, 56);

    auto* flecha = crearFlechaSelector(pagina);
    flecha->setObjectName("flechaMenu");
    flecha->setGeometry(204, 492, 45, 48);

    // La flecha "respira" de lado a lado para indicar la opción elegida
    auto* pulso = new QTimer(pagina);
    connect(pulso, &QTimer::timeout, flecha, [flecha] {
        const int fase = flecha->property("fase").toInt() + 1;
        flecha->setProperty("fase", fase);
        flecha->move(flecha->property("baseX").toInt() + ((fase % 2) ? 6 : 0), flecha->y());
    });
    pulso->start(280);

    auto* avisoEsc = new QLabel("↑↓ / CLICK: Elegir   |   ENTER: Aceptar   |   ESC: Salir", pagina);
    avisoEsc->setGeometry(250, 564, 460, 24);
    avisoEsc->setAlignment(Qt::AlignCenter);
    avisoEsc->setStyleSheet(
        "color:#c9d3f2;background:transparent;"
        "font-size:12px;font-weight:bold;");

    connect(m_jugar, &QPushButton::clicked, this, [this] {
        m_paginas->setCurrentWidget(m_dificultad);
        enfocarDificultad(0);
    });
    connect(m_salir, &QPushButton::clicked, this, &QWidget::close);
    return pagina;
}

QWidget* MainWindow::crearDificultad()
{
    auto* pagina = new QWidget(this);
    pagina->setObjectName("paginaDificultad");

    auto* fondo = new QLabel(pagina);
    fondo->setObjectName("fondoDificultad");
    fondo->setGeometry(-57, 0, 1075, 600);   // misma proporción de la imagen (antes se estiraba)
    fondo->setScaledContents(true);
    fondo->setAttribute(Qt::WA_TransparentForMouseEvents);
    fondo->setPixmap(QPixmap(":/fondos/dificultad_facil.jpg"));

    // Zonas de clic encima de los botones FÁCIL / DIFÍCIL tal como están dibujados
    m_facil = crearZonaClic(pagina);
    m_facil->setGeometry(300, 314, 360, 110);

    m_dificil = crearZonaClic(pagina);
    m_dificil->setGeometry(300, 444, 360, 111);

    m_volver = crearZonaClic(pagina);
    m_volver->setGeometry(0, 0, 1, 1);

    auto* aviso = new QLabel("↑↓ / CLICK: Elegir dificultad   |   ENTER: Confirmar   |   ESC: Volver", pagina);
    aviso->setGeometry(220, 566, 520, 26);
    aviso->setAlignment(Qt::AlignCenter);
    aviso->setStyleSheet(
        "color:#ffe9a3;background:rgba(0, 0, 0, 165);border-radius:6px;"
        "font-size:12px;font-weight:bold;");

    connect(m_facil, &QPushButton::clicked, this, [this] {
        m_esDificil = false;
        m_paginas->setCurrentWidget(m_comoJugar);
        enfocarComoJugar(0);
    });
    connect(m_dificil, &QPushButton::clicked, this, [this] {
        m_esDificil = true;
        m_paginas->setCurrentWidget(m_comoJugar);
        enfocarComoJugar(0);
    });
    connect(m_volver, &QPushButton::clicked, this, [this] {
        m_paginas->setCurrentWidget(m_menu);
        enfocarMenu(0);
        reproducirMusica(":/audio/selva.mp3");
    });
    return pagina;
}

QWidget* MainWindow::crearComoJugar()
{
    auto* pagina = new QWidget(this);
    pagina->setObjectName("paginaComoJugar");
    pagina->setStyleSheet("#paginaComoJugar{border-image:url(:/fondos/nivel1.jpg) 0 0 0 0 stretch stretch;}");

    auto* capaOscura = new QWidget(pagina);
    capaOscura->setGeometry(0, 0, 960, 600);
    capaOscura->setStyleSheet("background:rgba(4, 8, 30, 205);");

    auto* panel = new QWidget(capaOscura);
    panel->setGeometry(150, 55, 660, 490);
    panel->setStyleSheet("background:rgba(14, 22, 62, 240);border:3px solid #8f9ab3;border-radius:14px;");

    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(32, 24, 32, 24);
    layout->setSpacing(14);

    auto* titulo = new QLabel("CÓMO JUGAR", panel);
    titulo->setAlignment(Qt::AlignCenter);
    titulo->setStyleSheet("color:#ffd93b;font-family:'Arial Black','Arial';font-size:30px;font-weight:900;"
                          "letter-spacing:2px;border:0;background:transparent;");
    layout->addWidget(titulo);

    auto* subtitulo = new QLabel("Defiende el Río Amazonas y Leticia usando los controles:", panel);
    subtitulo->setAlignment(Qt::AlignCenter);
    subtitulo->setStyleSheet("color:#c9d3f2;font-size:15px;border:0;background:transparent;");
    layout->addWidget(subtitulo);

    auto* cuadroControles = new QWidget(panel);
    cuadroControles->setStyleSheet("background:rgba(6, 10, 34, 210);border:2px solid #3c4f9e;border-radius:10px;");
    auto* grid = new QGridLayout(cuadroControles);
    grid->setContentsMargins(24, 18, 24, 18);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(12);

    const QList<QPair<QString, QString>> controles = {
        {"A / Flecha izquierda", "Moverse a la izquierda"},
        {"D / Flecha derecha", "Moverse a la derecha"},
        {"Espacio / Flecha arriba", "Saltar / Soltarse de liana"},
        {"F o X", "Atacar / Lanzar barriles"},
        {"Escape", "Regresar / Saltar cinemática"},
        {"Bananas en el aire", "Atrápalas desde las lianas para curarte"}
    };

    for (int i = 0; i < controles.size(); ++i) {
        auto* tecla = new QLabel(controles[i].first, cuadroControles);
        tecla->setStyleSheet("color:#ffd93b;font-size:16px;font-weight:bold;border:0;background:transparent;");
        auto* accion = new QLabel(controles[i].second, cuadroControles);
        accion->setStyleSheet("color:#ffffff;font-size:16px;border:0;background:transparent;");
        grid->addWidget(tecla, i, 0);
        grid->addWidget(accion, i, 1);
    }
    layout->addWidget(cuadroControles);
    layout->addStretch();

    auto* filaBotones = new QHBoxLayout();
    filaBotones->setSpacing(14);
    m_continuarJuego = crearBotonRetro("NIVEL 1 (RÍO)", panel);
    m_probarNivel2 = crearBotonRetro("NIVEL 2 (SELVA)", panel);
    m_volverDificultad = crearBotonRetro("VOLVER", panel);
    filaBotones->addWidget(m_continuarJuego);
    filaBotones->addWidget(m_probarNivel2);
    filaBotones->addWidget(m_volverDificultad);
    layout->addLayout(filaBotones);

    connect(m_continuarJuego, &QPushButton::clicked, this, [this] {
        reproducirVideoTransicion(":/videos/intro_nivel1.mp4", [this] {
            iniciarNivel1();
        });
    });
    connect(m_probarNivel2, &QPushButton::clicked, this, [this] {
        reproducirVideoTransicion(":/videos/intro_nivel2.mp4", [this] {
            iniciarNivel2();
        });
    });
    connect(m_volverDificultad, &QPushButton::clicked, this, [this] {
        m_paginas->setCurrentWidget(m_dificultad);
        enfocarDificultad(m_esDificil ? 1 : 0);
    });

    return pagina;
}

QWidget* MainWindow::crearPaginaVideo()
{
    auto* pagina = new QWidget(this);
    pagina->setStyleSheet("background:black;");

    m_videoWidget->setParent(pagina);
    m_videoWidget->setGeometry(0, 0, 960, 600);

    auto* aviso = new QLabel("ESC / ENTER: Saltar", pagina);
    aviso->setGeometry(765, 558, 175, 28);
    aviso->setAlignment(Qt::AlignCenter);
    aviso->setStyleSheet(
        "color:#ffe59a;background:rgba(0, 0, 0, 165);border:1px solid #d79d4c;"
        "border-radius:6px;font-size:12px;font-weight:bold;");
    aviso->raise();

    return pagina;
}

QWidget* MainWindow::crearResultado(bool esVictoria)
{
    auto* pagina = new QWidget(this);
    const QString obj = esVictoria ? "paginaVictoria" : "paginaDerrota";
    const QString fondo = esVictoria ? ":/fondos/victoria.jpg" : ":/fondos/derrota.jpg";
    pagina->setObjectName(obj);
    pagina->setStyleSheet(QString("#%1{border-image:url(%2) 0 0 0 0 stretch stretch;}").arg(obj, fondo));

    auto* botonMenu = crearZonaClic(pagina);
    botonMenu->setGeometry(0, 0, 960, 600);

    auto* aviso = new QLabel("ENTER / ESC / CLICK: Volver al menú", pagina);
    aviso->setGeometry(310, 558, 340, 28);
    aviso->setAlignment(Qt::AlignCenter);
    aviso->setStyleSheet(
        "color:#ffe9a3;background:rgba(0, 0, 0, 165);border-radius:6px;"
        "font-size:13px;font-weight:bold;");

    connect(botonMenu, &QPushButton::clicked, this, [this] {
        m_paginas->setCurrentWidget(m_menu);
        enfocarMenu(0);
        reproducirMusica(":/audio/selva.mp3");
    });

    return pagina;
}

void MainWindow::iniciarNivel1()
{
    m_paginas->setCurrentWidget(m_prueba);
    m_prueba->iniciarPrueba(m_esDificil);
    m_prueba->setFocus();
    reproducirMusica(":/audio/rio.mp3");
}

void MainWindow::iniciarNivel2()
{
    m_paginas->setCurrentWidget(m_nivel2);
    m_nivel2->iniciarNivel2(m_esDificil);
    m_nivel2->setFocus();
    reproducirMusica(":/audio/selva.mp3");
}

void MainWindow::reproducirVideoTransicion(const QString& recursoVideo, std::function<void()> alTerminar)
{
    m_musica->stop();
    m_accionPostVideo = std::move(alTerminar);

    const QString archivoLocal = prepararArchivoLocal(recursoVideo);
    if (archivoLocal.isEmpty()) {
        finalizarVideoActual();
        return;
    }

    m_paginas->setCurrentWidget(m_paginaVideo);
    setFocus();
    m_reproductorVideo->stop();
    m_reproductorVideo->setSource(QUrl::fromLocalFile(archivoLocal));
    m_reproductorVideo->play();
}

void MainWindow::finalizarVideoActual()
{
    m_reproductorVideo->stop();
    auto accion = std::move(m_accionPostVideo);
    m_accionPostVideo = nullptr;
    if (accion)
        accion();
}

void MainWindow::mostrarVictoria()
{
    m_paginas->setCurrentWidget(m_victoria);
    setFocus();
    reproducirMusica(":/audio/victoria.mp3");
}

void MainWindow::mostrarDerrota()
{
    m_paginas->setCurrentWidget(m_derrota);
    setFocus();
    reproducirMusica(":/audio/derrota.mp3");
}

QString MainWindow::prepararArchivoLocal(const QString& recurso)
{
    if (m_archivosLocales.contains(recurso))
        return m_archivosLocales.value(recurso);

    const QString nombre = recurso.section('/', -1);
    const QString carpeta = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                            + QDir::separator() + "DonkeyKongBase";
    QDir().mkpath(carpeta);
    const QString destino = carpeta + QDir::separator() + nombre;

    if (!QFile::exists(destino)) {
        if (!QFile::copy(recurso, destino)) {
            qWarning() << "No se pudo copiar el recurso a" << destino
                       << "El recurso existe:" << QFile::exists(recurso);
            return {};
        }
    }
    m_archivosLocales.insert(recurso, destino);
    return destino;
}

void MainWindow::reproducirMusica(const QString& recurso)
{
    m_musica->stop();
    const QString archivoLocal = prepararArchivoLocal(recurso);
    if (archivoLocal.isEmpty())
        return;
    m_musica->setSource(QUrl::fromLocalFile(archivoLocal));
    m_musica->setLoops(QMediaPlayer::Infinite);
    m_musica->play();
}

void MainWindow::seleccionarBoton(QPushButton* boton)
{
    if (boton)
        boton->click();
}

void MainWindow::enfocarMenu(int indice)
{
    m_menuIndice = (indice + 2) % 2;
    setFocus();

    if (auto* flecha = m_menu->findChild<QLabel*>("flechaMenu")) {
        const int xFlecha = (m_menuIndice == 0) ? 204 : 484;
        flecha->setProperty("baseX", xFlecha);
        flecha->move(xFlecha, 492);
    }
    marcarSeleccion(m_jugar, m_menuIndice == 0);
    marcarSeleccion(m_salir, m_menuIndice == 1);
}

void MainWindow::enfocarDificultad(int indice)
{
    m_dificultadIndice = (indice + 2) % 2;
    setFocus();

    if (auto* fondo = m_dificultad->findChild<QLabel*>("fondoDificultad")) {
        const QString ruta = (m_dificultadIndice == 1)
        ? ":/fondos/dificultad_dificil.jpg"
        : ":/fondos/dificultad_facil.jpg";
        fondo->setPixmap(QPixmap(ruta));
    }
}

void MainWindow::enfocarComoJugar(int indice)
{
    const QList<QPushButton*> botones{m_continuarJuego, m_probarNivel2, m_volverDificultad};
    m_comoJugarIndice = (indice + botones.size()) % botones.size();
    botones[m_comoJugarIndice]->setFocus();
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (m_paginas->currentWidget() == m_paginaVideo) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter ||
            event->key() == Qt::Key_Space || event->key() == Qt::Key_Escape) {
            finalizarVideoActual();
            return;
        }
    } else if (m_paginas->currentWidget() == m_menu) {
        if (event->key() == Qt::Key_0) {
            reproducirVideoTransicion(":/videos/intro_nivel1.mp4", [this] { iniciarNivel1(); });
            return;
        }
        if (event->key() == Qt::Key_1) {
            reproducirVideoTransicion(":/videos/intro_nivel2.mp4", [this] { iniciarNivel2(); });
            return;
        }
        if (event->key() == Qt::Key_2) {
            reproducirVideoTransicion(":/videos/final_juego.mp4", [this] { mostrarVictoria(); });
            return;
        }
        if (event->key() == Qt::Key_Escape) {
            close();
            return;
        }
        if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Up) { enfocarMenu(m_menuIndice - 1); return; }
        if (event->key() == Qt::Key_Right || event->key() == Qt::Key_Down) { enfocarMenu(m_menuIndice + 1); return; }
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
            seleccionarBoton(m_menuIndice == 0 ? m_jugar : m_salir);
            return;
        }
    } else if (m_paginas->currentWidget() == m_dificultad) {
        if (event->key() == Qt::Key_Up) { enfocarDificultad(m_dificultadIndice - 1); return; }
        if (event->key() == Qt::Key_Down) { enfocarDificultad(m_dificultadIndice + 1); return; }
        if (event->key() == Qt::Key_Escape) { m_paginas->setCurrentWidget(m_menu); enfocarMenu(0); reproducirMusica(":/audio/selva.mp3"); return; }
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
            seleccionarBoton(m_dificultadIndice == 0 ? m_facil : m_dificil);
            return;
        }
    } else if (m_paginas->currentWidget() == m_comoJugar) {
        if (event->key() == Qt::Key_Left || event->key() == Qt::Key_Up) { enfocarComoJugar(m_comoJugarIndice - 1); return; }
        if (event->key() == Qt::Key_Right || event->key() == Qt::Key_Down) { enfocarComoJugar(m_comoJugarIndice + 1); return; }
        if (event->key() == Qt::Key_Escape) {
            m_paginas->setCurrentWidget(m_dificultad);
            enfocarDificultad(m_esDificil ? 1 : 0);
            return;
        }
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space) {
            seleccionarBoton(qobject_cast<QPushButton*>(QApplication::focusWidget()));
            return;
        }
    } else if (m_paginas->currentWidget() == m_victoria || m_paginas->currentWidget() == m_derrota) {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Escape) {
            m_paginas->setCurrentWidget(m_menu);
            enfocarMenu(0);
            reproducirMusica(":/audio/selva.mp3");
            return;
        }
    }
    QMainWindow::keyPressEvent(event);
}