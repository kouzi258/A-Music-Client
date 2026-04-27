#ifndef QQMUSIC_H
#define QQMUSIC_H

#include <QWidget>
#include "volumetool.h"
#include "musiclist.h"
#include "commonpage.h"
#include "lrcpage.h"
#include "wsclient.h"
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QPropertyAnimation>
#include <QSqlDatabase>



QT_BEGIN_NAMESPACE
namespace Ui { class QQMusic; }
QT_END_NAMESPACE

class QQMusic : public QWidget
{
    Q_OBJECT

public:
    QQMusic(QWidget *parent = nullptr);
    ~QQMusic();

    void initUi();

    void initSqlite();

    void initMusicList();

    void initPlayer();

    void initWebSocket();

    QJsonArray randomPiction();

    void connectSignalAndSlots();

    void updateBtformAnimal();

    void onQQMusicQuit();

protected:
    void mouseMoveEvent(QMouseEvent *event);
    void mousePressEvent(QMouseEvent *event);


private slots:
    void on_quit_clicked();
    void onBtFormClick(int pageId);
    void updateLikeMusicAndPage(bool isLike, const QString& musicId);

    void on_volume_clicked();

    void on_addLocal_clicked();

    void onLrcWordClicked();

    void onPlayMusic();


    void onPlayUpClicked();


    void onPlayDownClicked();


    void onPlaybackModeClicked();

    void onPlayAll(PageType pageType); 
    void playAllMusicOfCommonPage(CommonPage* page, int index);
    void playMusicByIndex(CommonPage* page, int index);


    void setPlayerMuted(bool isMuted);


    void setPlayerVolume(int volume);



    void onPlayerStateChanged();
    void onPlaybackModeChanged(QMediaPlaylist::PlaybackMode playbackMode);
    void onCurrentIndexChanged(int index);   

    void onDurationChanged(qint64 duration);  
    void onPositionChanged(qint64 position);
    void onMusicSliderChanged(float ration);  
    void onMetaDataAvailableChanged(bool available); 
    void on_skin_clicked();

    void on_min_clicked();

private:
    Ui::QQMusic *ui;

    QPoint  dragPos;

    QSqlDatabase sqlite;
    MusicList musicList;  

    VolumeTool* volumeTool;

    LrcPage* lrcPage;
    QPropertyAnimation* lrcPageAnimal;

    QMediaPlayer* player;      
    QMediaPlaylist* playList;   

    WebSocketClient* wsClient;

    CommonPage* currentPage; 
    int currentIndex;         

    qint64 totalTime;         
    bool isDrag;
};
#endif // QQMUSIC_H
