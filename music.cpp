#include "music.h"
#include <QUuid>
#include <QMediaPlayer>
#include <QMediaMetaData>
#include <QDebug>
#include <QCoreApplication>
#include <QThread>
#include <QEventLoop>
#include <QTimer>
#include <QObject>
#include <QSqlQuery>
#include <QSqlError>

Music::Music()
    : isLike(false)
    , isHistory(false)
{

}

Music::Music(QUrl url)
    : isLike(false)
    , isHistory(false)
    , musicUrl(url)
{

    musicId = QUuid::createUuid().toString();
    parseMediaMetaMusic();
}

void Music::setMusicId(const QString &musicId)
{
    this->musicId = musicId;
}

void Music::setMusicName(const QString& musicName)
{
    this->musicName = musicName;
}

void Music::setMusicSinger(const QString& musicSinger)
{
    this->musicSinger = musicSinger;
}

void Music::setMusicAlbum(const QString& musicAlbumn)
{
    this->musicAlbumn = musicAlbumn;
}

void Music::setMusicDuration(qint64 duration)
{
    this->duration = duration;
}
void Music::setIsLike(bool isLike)
{
    this->isLike = isLike;
}

void Music::setIsHistory(bool isHistory)
{
    this->isHistory = isHistory;
}

void Music::setMusicUrl(QUrl musicUrl)
{
    this->musicUrl = musicUrl;
}

QString Music::getMusicName()const
{
    return musicName;
}

QString Music::getMusicSinger()const
{
    return musicSinger;
}

QString Music::getMusicAlbum()const
{
    return musicAlbumn;
}

qint64 Music::getMusicDuration()const
{
    return duration;
}

bool Music::getIsLike()const
{
    return isLike;
}

bool Music::getIsHistory()const
{
    return isHistory;
}

QUrl Music::getMusicUrl()const
{
    return musicUrl;
}

QString Music::getMusicId() const
{
    return musicId;
}

QString Music::getLrcFilePath() const
{

    QString lrcPath = musicUrl.toLocalFile();
    lrcPath.replace(".mp3", ".lrc");
    lrcPath.replace(".flac", ".lrc");
    lrcPath.replace(".mpga", ".lrc");

    return lrcPath;
}

void Music::InsertMusicToDB()
{

    QSqlQuery query;


    query.prepare("SELECT EXISTS (SELECT 1 FROM MusicInfo WHERE musicId = ?)");
    query.addBindValue(musicId);
    if(!query.exec())
    {
        qDebug()<<"查询失败: "<<query.lastError().text();
        return;
    }

    if(query.next())
    {
        bool isExists = query.value(0).toBool();
        if(isExists)
        {

            query.prepare("UPDATE MusicInfo SET isLike = ?, isHistory = ? WHERE musicId = ?");
            query.addBindValue(isLike? 1 : 0);
            query.addBindValue(isHistory? 1 : 0);
            query.addBindValue(musicId);
            if(!query.exec())
            {
                qDebug()<<"更新失败: "<<query.lastError().text();
            }

            qDebug()<<"更新music信息: "<<musicName<<" "<<musicId;
        }
        else
        {

            query.prepare("INSERT INTO MusicInfo(musicId, musicName, musicSinger, albumName, musicUrl,\
                          duration, isLike, isHistory)\
                    VALUES(?,?,?,?,?,?,?,?)");
            query.addBindValue(musicId);
            query.addBindValue(musicName);
            query.addBindValue(musicSinger);
            query.addBindValue(musicAlbumn);
            query.addBindValue(musicUrl.toLocalFile());
            query.addBindValue(duration);
            query.addBindValue(isLike ? 1 : 0);
            query.addBindValue(isHistory? 1 : 0);

            if(!query.exec())
            {
                qDebug()<<"插入失败: "<<query.lastError().text();
                return;
            }

            qDebug()<<"插入music信息: "<<musicName<<" "<<musicId;
        }
    }

}

void Music::parseMediaMetaMusic()
{
    QMediaPlayer player;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    player.setSource(musicUrl);
#else
    player.setMedia(musicUrl);
#endif

    QEventLoop loop;
    QTimer timer;
    QTimer timeoutTimer; 
    
    timer.setInterval(50);
    timeoutTimer.setInterval(5000); 
    
    timer.start();
    timeoutTimer.start();
    
    QObject::connect(&timer, &QTimer::timeout, [&](){
        if(player.mediaStatus() == QMediaPlayer::LoadedMedia || 
           player.mediaStatus() == QMediaPlayer::BufferedMedia)
        {
            loop.quit();
        }
    });
    
    // 超时处理
    QObject::connect(&timeoutTimer, &QTimer::timeout, [&](){
        qDebug() << "元数据加载超时，退出等待";
        loop.quit();
    });
    
    loop.exec();
    timer.stop();
    timeoutTimer.stop();

    // 获取元数据
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    QMediaMetaData meta = player.metaData();
    musicName = meta.stringValue(QMediaMetaData::Title);
    musicSinger = meta.stringValue(QMediaMetaData::Author);
    musicAlbumn = meta.stringValue(QMediaMetaData::AlbumTitle);
#else
    musicName = player.metaData(QStringLiteral("Title")).toString();
    musicSinger = player.metaData(QStringLiteral("Author")).toString();
    if (musicSinger.isEmpty())
    {
        const QVariant artists = player.metaData(QStringLiteral("ContributingArtist"));
        if (artists.canConvert<QStringList>())
        {
            const QStringList artistList = artists.toStringList();
            if (!artistList.isEmpty())
            {
                musicSinger = artistList.first();
            }
        }
    }
    musicAlbumn = player.metaData(QStringLiteral("AlbumTitle")).toString();
#endif
    
    duration = player.duration();
    if (musicName.isEmpty()) musicName = "";
    if (musicSinger.isEmpty()) musicSinger = "";
    if (musicAlbumn.isEmpty()) musicAlbumn = "";

    qDebug() << "元数据获取结果 -" << "标题:" << musicName << "歌手:" << musicSinger << "专辑:" << musicAlbumn << "时长:" << duration;

    QString fileName = musicUrl.fileName();

    int index = fileName.indexOf('-');


    if(musicName.isEmpty())
    {
        if(index != -1)
        {

            musicName = fileName.mid(0, index).trimmed();
        }
        else
        {

            musicName = fileName.mid(0, fileName.indexOf('.')).trimmed();
        }
    }


    if(musicSinger.isEmpty())
    {
        if(index != -1)
        {
            musicSinger = fileName.mid(index+1, fileName.indexOf('.')-index-1).trimmed();
        }
        else
        {
            musicSinger = "未知歌手";
        }
    }


    if(musicAlbumn.isEmpty())
    {
        musicAlbumn = "未知专辑";
    }


    qDebug()<<fileName<<musicSinger<<":"<<musicAlbumn<<":"<<duration;
}





