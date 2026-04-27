#include "qqmusic.h"
#include "ui_qqmusic.h"

#include <QMouseEvent>
#include <QDebug>

#include <QGraphicsDropShadowEffect>
#include <QJsonObject>
#include <QJsonArray>
#include <QFileDialog>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QUrl>

#include <algorithm>
#include <random>



QQMusic::QQMusic(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::QQMusic)
    , currentIndex(-1)
    , wsClient(nullptr)
{
    ui->setupUi(this);

    initUi();

    initSqlite();

    initPlayer();

    initWebSocket();

    initMusicList();

    connectSignalAndSlots();
}

QQMusic::~QQMusic()
{
    delete ui;
}

void QQMusic::initUi()
{
    this->setWindowFlag(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowIcon(QIcon(":/images/tubiao.png"));
    ui->max->setEnabled(false);

 
    QSystemTrayIcon* trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(QIcon(":/images/tubiao.png"));
    trayIcon->show();

    QMenu* trayMenu = new QMenu();
    trayMenu->addAction("显示", this, &QWidget::showNormal);
    trayMenu->addAction("退出", this, &QQMusic::onQQMusicQuit);
    trayIcon->setContextMenu(trayMenu);


    QGraphicsDropShadowEffect* shadowEffect = new QGraphicsDropShadowEffect(this);

    shadowEffect->setOffset(0, 0);
    shadowEffect->setColor("#000000"); 
    shadowEffect->setBlurRadius(10);
    this->setGraphicsEffect(shadowEffect);


    ui->rec->setIconAndText(":/images/rec.png", "推荐", 0);
    ui->radio->setIconAndText(":/images/radio.png", "电台", 1);
    ui->music->setIconAndText(":/images/music.png", "音乐馆", 2);
    ui->like->setIconAndText(":/images/like.png", "我喜欢", 3);
    ui->local->setIconAndText(":/images/local.png", "本地下载", 4);
    ui->recent->setIconAndText(":/images/recent.png", "最近播放", 5);


    ui->stackedWidget->setCurrentIndex(4);
    currentPage = ui->localPage;

    ui->local->showAnimal(true);


    srand(time(NULL));
    ui->recMusicBox->initRecBoxUi(randomPiction(), 1);
    ui->supplyMuscBox->initRecBoxUi(randomPiction(), 2);

    ui->likePage->setCommonPageUI("我喜欢", ":/images/ilikebg.png");
    ui->localPage->setCommonPageUI("本地音乐", ":/images/localbg.png");
    ui->recentPage->setCommonPageUI("最近播放", ":/images/recentbg.png");


    ui->play->setIcon(QIcon(":/images/play_2.png"));
    ui->playMode->setIcon(QIcon(":/images/shuffle_2.png"));


    volumeTool = new VolumeTool(this);


    lrcPage = new LrcPage(this);
    lrcPage->setGeometry(10, 10, lrcPage->width(), lrcPage->height());
    lrcPage->hide();


    lrcPageAnimal = new QPropertyAnimation(lrcPage, "geometry", this);
    lrcPageAnimal->setDuration(500);
    lrcPageAnimal->setStartValue(QRect(10, 10+lrcPage->height(), lrcPage->width(), lrcPage->height()));
    lrcPageAnimal->setEndValue(QRect(10, 10, lrcPage->width(), lrcPage->height()));
}

void QQMusic::initSqlite()
{

    QSqlDatabase sqlite = QSqlDatabase::addDatabase("QSQLITE");

    sqlite.setDatabaseName("QQMusic.db");


    if(!sqlite.open())
    {
        QMessageBox::critical(this, "QQMusic", "数据库打开失败!!!");
        return;
    }

    qDebug()<<"QQMusic数据库连接成功";

  
    QString sql = "CREATE TABLE IF NOT EXISTS MusicInfo(\
                      id INTEGER PRIMARY KEY AUTOINCREMENT,\
                      musicId varchar(50) UNIQUE,\
                      musicName varchar(50),\
                      musicSinger varchar(50), \
                      albumName varchar(50),\
                      musicUrl varchar(256),\
                      duration BIGINT,\
                      isLike INTEGER,\
                      isHistory INTEGER)";

    QSqlQuery query;
    if(!query.exec(sql))
    {
        QMessageBox::critical(this, "QQMusic", "初始化错误!!!");
        return;
    }

    qDebug()<<"QQMusic表创建成功!!!";
}

void QQMusic::initMusicList()
{
    musicList.readFromDB();

    ui->likePage->setMusicListType(PageType::LIKE_PAGE);
    ui->likePage->reFresh(musicList);

    ui->localPage->setMusicListType(PageType::LOCAL_PAGE);
    ui->localPage->reFresh(musicList);

    ui->localPage->addMusicToPlaylist(musicList, playList);

    ui->recentPage->setMusicListType(PageType::HISTORY_PAGE);
    ui->recentPage->reFresh(musicList);
}

void QQMusic::initPlayer()
{

    player = new QMediaPlayer(this);
    playList = new QMediaPlaylist(this);


    playList->setPlaybackMode(QMediaPlaylist::Random);


    player->setPlaylist(playList);


    player->setVolume(20);



    connect(player, &QMediaPlayer::stateChanged, this, &QQMusic::onPlayerStateChanged);


    connect(player, &QMediaPlayer::durationChanged, this, &QQMusic::onDurationChanged);


    connect(player, &QMediaPlayer::positionChanged, this, &QQMusic::onPositionChanged);


    connect(player, &QMediaPlayer::metaDataAvailableChanged, this, &QQMusic::onMetaDataAvailableChanged);


    connect(playList, &QMediaPlaylist::playbackModeChanged, this, &QQMusic::onPlaybackModeChanged);


    connect(playList, &QMediaPlaylist::currentIndexChanged, this, &QQMusic::onCurrentIndexChanged);
}

void QQMusic::initWebSocket()
{
    wsClient = new WebSocketClient(this);

    const QString wsUrlText = qEnvironmentVariable("QQMUSIC_WS_URL", "ws://127.0.0.1:18080");
    const QUrl wsUrl(wsUrlText);
    if (!wsUrl.isValid())
    {
        qDebug() << "WebSocket URL invalid:" << wsUrlText;
        return;
    }

    connect(wsClient, &WebSocketClient::connected, this, [=]() {
        qDebug() << "WebSocket connected:" << wsUrl.toString();
    });

    connect(wsClient, &WebSocketClient::disconnected, this, [=]() {
        qDebug() << "WebSocket disconnected, waiting for reconnect...";
    });

    connect(wsClient, &WebSocketClient::healthReady, this, [=]() {
        qDebug() << "WebSocket health handshake ok";
    });

    connect(wsClient, &WebSocketClient::errorOccurred, this, [=](const QString& err) {
        qDebug() << "WebSocket error:" << err;
    });

    wsClient->start(wsUrl);
}

QJsonArray QQMusic::randomPiction()
{

    QVector<QString> vecImageName;
    vecImageName<<"001.png"<<"003.png"<<"004.png"<<"005.png"<<"006.png"<<"007.png"
                <<"008.png"<<"009.png"<<"010.png"<<"011.png"<<"012.png"<<"013.png"
                <<"014.png"<<"015.png"<<"016.png"<<"017.png"<<"018.png"<<"019.png"
                <<"020.png"<<"021.png"<<"022.png"<<"023.png"<<"024.png"<<"025.png"
                <<"026.png"<<"027.png"<<"028.png"<<"029.png"<<"030.png"<<"031.png"
                <<"032.png"<<"033.png"<<"034.png"<<"035.png"<<"036.png"<<"037.png"
                <<"038.png"<<"039.png"<<"040.png";

    std::mt19937 rng(std::random_device{}());
    std::shuffle(vecImageName.begin(), vecImageName.end(), rng);

    QJsonArray objArray;
    for(int i = 0; i < vecImageName.size(); ++i)
    {
        QJsonObject obj;
        obj.insert("path", ":/images/rec/"+vecImageName[i]);

        QString strText = QString("推荐-%1").arg(i, 3, 10, QChar('0'));
        obj.insert("text", strText);

        objArray.append(obj);

    }

    return objArray;
}

void QQMusic::connectSignalAndSlots()
{

    connect(ui->rec, &BtForm::btClick, this, &QQMusic::onBtFormClick);
    connect(ui->radio, &BtForm::btClick, this, &QQMusic::onBtFormClick);
    connect(ui->music, &BtForm::btClick, this, &QQMusic::onBtFormClick);
    connect(ui->like, &BtForm::btClick, this, &QQMusic::onBtFormClick);
    connect(ui->local, &BtForm::btClick, this, &QQMusic::onBtFormClick);
    connect(ui->recent, &BtForm::btClick, this, &QQMusic::onBtFormClick);

    connect(ui->likePage, &CommonPage::updataLikeMusic, this, &QQMusic::updateLikeMusicAndPage);
    connect(ui->localPage, &CommonPage::updataLikeMusic, this, &QQMusic::updateLikeMusicAndPage);
    connect(ui->recentPage, &CommonPage::updataLikeMusic, this, &QQMusic::updateLikeMusicAndPage);



    connect(ui->play, &QPushButton::clicked, this, &QQMusic::onPlayMusic);
    connect(ui->playUp, &QPushButton::clicked, this, &QQMusic::onPlayUpClicked);
    connect(ui->playDown, &QPushButton::clicked, this, &QQMusic::onPlayDownClicked);
    connect(ui->playMode, &QPushButton::clicked, this, &QQMusic::onPlaybackModeClicked);


    connect(ui->likePage, &CommonPage::playAll, this, &QQMusic::onPlayAll);
    connect(ui->localPage, &CommonPage::playAll, this, &QQMusic::onPlayAll);
    connect(ui->recentPage, &CommonPage::playAll, this, &QQMusic::onPlayAll);


    connect(ui->likePage, &CommonPage::playMusicByIndex, this, &QQMusic::playMusicByIndex);
    connect(ui->localPage, &CommonPage::playMusicByIndex, this, &QQMusic::playMusicByIndex);
    connect(ui->recentPage, &CommonPage::playMusicByIndex, this, &QQMusic::playMusicByIndex);


    connect(ui->lrcWord, &QPushButton::clicked, this, &QQMusic::onLrcWordClicked);


    connect(volumeTool, &VolumeTool::setMusicMuted, this, &QQMusic::setPlayerMuted);


    connect(volumeTool, &VolumeTool::setMusicVolume, this, &QQMusic::setPlayerVolume);


    connect(ui->progressBar, &MusicSlider::setMusicSliderPositon, this, &QQMusic::onMusicSliderChanged);
}

void QQMusic::updateBtformAnimal()
{

    int index = ui->stackedWidget->indexOf(currentPage);
    if(-1 == index)
    {
        qDebug()<<"该页面不存在";
        return;
    }


    QList<BtForm*> btForms = this->findChildren<BtForm*>();
    for(auto btForm : btForms)
    {
        if(btForm->getPageId() == index)
        {

            btForm->showAnimal(true);
        }
        else
        {
            btForm->showAnimal(false);
        }
    }
}

void QQMusic::onQQMusicQuit()
{

    if (wsClient)
    {
        wsClient->stop();
    }

    musicList.writeToDB();


    sqlite.close();


    close();
}

void QQMusic::mouseMoveEvent(QMouseEvent *event)
{
    if(event->buttons() == Qt::LeftButton && isDrag)
    {
        move(event->globalPos() - dragPos);

        qDebug()<<"mouse move";
        return;
    }

    QWidget::mouseMoveEvent(event);
}

void QQMusic::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton)
    {
        isDrag = true;

        dragPos = event->globalPos() - geometry().topLeft();
        return;
    }

     QWidget::mousePressEvent(event);
}

void QQMusic::on_quit_clicked()
{
    hide();
}

void QQMusic::onBtFormClick(int pageId)
{

    QList<BtForm*> btFormList = this->findChildren<BtForm*>();
    for(auto btForm : btFormList)
    {
        if(btForm->getPageId() != pageId)
        {
            btForm->clearBackground();
        }
    }

    ui->stackedWidget->setCurrentIndex(pageId);
    qDebug()<<"切换页面"<<pageId;

    isDrag = false;
}

void QQMusic::updateLikeMusicAndPage(bool isLike, const QString &musicId)
{

    auto it = musicList.findMusicByMusicId(musicId);
    if(it != musicList.end())
    {
        it->setIsLike(isLike);
    }


    ui->likePage->reFresh(musicList);
    ui->localPage->reFresh(musicList);
    ui->recentPage->reFresh(musicList);
}

void QQMusic::on_volume_clicked()
{

    QPoint point = ui->volume->mapToGlobal(QPoint(0, 0));


    QPoint volumeLeftTop = point - QPoint(volumeTool->width()/2, volumeTool->height());

    volumeLeftTop.setX(volumeLeftTop.x()+15);
    volumeLeftTop.setY(volumeLeftTop.y()+30);


    volumeTool->move(volumeLeftTop);


    volumeTool->show();
}

void QQMusic::on_addLocal_clicked()
{
    QFileDialog fileDialog(this);

    fileDialog.setWindowTitle("添加本地下载音乐");

    QDir dir(QDir::currentPath());
    dir.cdUp();
    QString projectPaht = dir.path();
    projectPaht += "/QQMusic/musics/";
    qDebug()<<projectPaht;
    fileDialog.setDirectory(projectPaht);


    fileDialog.setFileMode(QFileDialog::ExistingFiles);



    QStringList mimeTypeFilters;
     mimeTypeFilters << "application/octet-stream";    
     fileDialog.setMimeTypeFilters(mimeTypeFilters);

    if(QDialog::Accepted == fileDialog.exec())
    {

        QList<QUrl> fileUrls = fileDialog.selectedUrls();

        musicList.addMusicsByUrl(fileUrls);

        ui->stackedWidget->setCurrentIndex(4);

        ui->localPage->reFresh(musicList);


        ui->localPage->addMusicToPlaylist(musicList, playList);
    }
}

void QQMusic::onLrcWordClicked()
{
    lrcPage->show();
    lrcPageAnimal->start();
}



void QQMusic::onPlayMusic()
{
    if(QMediaPlayer::PlayingState == player->state())
    {

        player->pause();

    }
    else if(QMediaPlayer::PausedState == player->state())
    {

        player->play();

    }
    else if(QMediaPlayer::StoppedState == player->state())
    {

        player->play();

    }
    else
    {
        qDebug()<<player->errorString();
    }
}

void QQMusic::onPlayUpClicked()
{
    playList->previous();
}

void QQMusic::onPlayDownClicked()
{
    playList->next();
}

void QQMusic::onPlaybackModeClicked()
{

    if(playList->playbackMode() == QMediaPlaylist::Loop)
    {

        playList->setPlaybackMode(QMediaPlaylist::Random);
        ui->playMode->setToolTip("随机播放");
    }
    else if(playList->playbackMode() == QMediaPlaylist::Random)
    {

        playList->setPlaybackMode(QMediaPlaylist::CurrentItemInLoop);
        ui->playMode->setToolTip("单曲循环");
    }
    else if(playList->playbackMode() == QMediaPlaylist::CurrentItemInLoop)
    {
        playList->setPlaybackMode(QMediaPlaylist::Loop);
        ui->playMode->setToolTip("列表循环");
    }
    else
    {

        qDebug()<<"暂不支持";
    }
}

void QQMusic::onPlayAll(PageType pageType)
{
    qDebug()<<"播放所有";

    CommonPage* page = ui->localPage;
    switch(pageType)
    {
    case PageType::LIKE_PAGE:
        page = ui->likePage;
        break;
    case PageType::LOCAL_PAGE:
        page = ui->localPage;
        break;
    case PageType::HISTORY_PAGE:
        page = ui->recentPage;
        break;
    default:
        qDebug()<<"暂不支持的页面";
    }


    playAllMusicOfCommonPage(page, 0);
}

void QQMusic::playAllMusicOfCommonPage(CommonPage *page, int index)
{
    currentPage = page;
    updateBtformAnimal();

    playList->clear();


    page->addMusicToPlaylist(musicList, playList);

    playList->setCurrentIndex(index);

    player->play();
}

void QQMusic::playMusicByIndex(CommonPage *page, int index)
{
    playAllMusicOfCommonPage(page, index);
}

void QQMusic::setPlayerMuted(bool isMuted)
{
    player->setMuted(isMuted);
}

void QQMusic::setPlayerVolume(int volume)
{
    player->setVolume(volume);
}

void QQMusic::onPlayerStateChanged()
{
    if(player->state() == QMediaPlayer::PlayingState)
    {
        ui->play->setIcon(QIcon(":/images/play_on.png"));
    }
    else
    {
        ui->play->setIcon(QIcon(":/images/play3.png"));
    }
}

void QQMusic::onPlaybackModeChanged(QMediaPlaylist::PlaybackMode playbackMode)
{
    if(playbackMode == QMediaPlaylist::Loop)
    {
        ui->playMode->setIcon(QIcon(":/images/list_play.png"));
    }
    else if(playbackMode == QMediaPlaylist::Random)
    {
        ui->playMode->setIcon(QIcon(":/images/shuffle_2.png"));
    }
    else if(playbackMode == QMediaPlaylist::CurrentItemInLoop)
    {
        ui->playMode->setIcon(QIcon(":/images/single_play.png"));
    }
    else
    {
        qDebug()<<"暂不支持该模式";
    }
}

void QQMusic::onCurrentIndexChanged(int index)
{
    currentIndex = index;

    QString musicId = currentPage->getMusicIdByIndex(index);


    auto it = musicList.findMusicByMusicId(musicId);
    if(it != musicList.end())
    {
        it->setIsHistory(true);
    }

    ui->recentPage->reFresh(musicList);
}

void QQMusic::onDurationChanged(qint64 duration)
{
    totalTime = duration;

    ui->totalTime->setText(QString("%1:%2").arg(duration/1000/60, 2, 10, QChar('0'))
                           .arg(duration/1000%60, 2, 10, QChar('0')));
}

void QQMusic::onPositionChanged(qint64 position)
{
    ui->currentTime->setText(QString("%1:%2").arg(position/1000/60, 2, 10, QChar('0'))
                                             .arg(position/1000%60, 2, 10, QChar('0')));

    ui->progressBar->setStep(position/(float)totalTime);

    if(currentIndex >= 0)
    {
        lrcPage->showLrcWordLine(position);
    }
}

void QQMusic::onMusicSliderChanged(float ration)
{
    qint64 duration = totalTime*ration;
    ui->currentTime->setText(QString("%1:%2").arg(duration/1000/60, 2, 10, QChar('0'))
                                             .arg(duration/1000%60, 2, 10, QChar('0')));

    player->setPosition(duration);
}

void QQMusic::onMetaDataAvailableChanged(bool available)
{
    (int)(available);
    QString musicId = currentPage->getMusicIdByIndex(currentIndex);
    auto it = musicList.findMusicByMusicId(musicId);

    QString musicName("未知歌曲");
    QString musicSinger("歌手位置");
    if(it != musicList.end())
    {
        musicName = it->getMusicName();
        musicSinger = it->getMusicSinger();
    }

    ui->musicName->setText(musicName);
    ui->musicSinger->setText(musicSinger);

    QVariant coverimage = player->metaData("ThumbnailImage");
    if(coverimage.isValid())
    {
        QImage image = coverimage.value<QImage>();
        ui->musicCover->setPixmap(QPixmap::fromImage(image));
        currentPage->setMusicImage(QPixmap::fromImage(image));
    }
    else
    {
        qDebug()<<"歌曲没有封面图";
        QString path = ":/images/rec/001.png";
        ui->musicCover->setPixmap(path);
        currentPage->setMusicImage(path);
    }
    ui->musicCover->setScaledContents(true);

    if(it != musicList.end())
    {
        QString lrcPath = it->getLrcFilePath();

        lrcPage->parseLrcFile(lrcPath);
    }
}



void QQMusic::on_skin_clicked()
{

    QMessageBox::information(this, "温馨提示", "换肤功能小哥哥正在紧急支持中...");
}

void QQMusic::on_min_clicked()
{
    showMinimized();
}

