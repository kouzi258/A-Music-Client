#include "musiclist.h"
#include <QMimeDatabase>
#include <QDebug>
#include <QSqlQuery>
#include <QSqlError>

MusicList::MusicList()
{

}

void MusicList::addMusicsByUrl(const QList<QUrl> &musicUrls)
{
    for(auto e : musicUrls)
    {

        #if 0
        auto it = begin();
        for(; it != end(); ++it)
        {
            if(it->getMusicUrl() == e)
            {
                break;
            }
        }

        if(it != end())
        {
            continue;
        }

        #endif

        QString musicPath = e.toLocalFile();
        if(musicPaths.contains(musicPath))
            continue;

        musicPaths.insert(musicPath);

        
        QMimeDatabase mimeDB;
        QMimeType mimeType = mimeDB.mimeTypeForFile(e.toLocalFile());
        QString mime = mimeType.name();

        if(mime == "audio/mpeg" || mime == "audio/flac" || mime == "audio/wav")
        {
            Music music(e);
            musicList.push_back(music);
        }
    }
}

iterator MusicList::findMusicByMusicId(const QString &musicId)
{
    for(auto it = begin(); it != end(); ++it)
    {
        if(it->getMusicId() == musicId)
            return it;
    }

    return end();
}

iterator MusicList::begin()
{
    return musicList.begin();
}

iterator MusicList::end()
{
    return musicList.end();
}

void MusicList::readFromDB()
{
    QSqlQuery query;
    query.prepare("SELECT musicId, musicName, musicSinger, albumName, musicUrl,\
                          duration, isLike, isHistory FROM MusicInfo");
    if(!query.exec())
    {
        qDebug()<<"数据库查询失败:"<<query.lastError().text();
        return;
    }

    while(query.next())
    {
        Music music;
        music.setMusicId(query.value(0).toString());
        music.setMusicName(query.value(1).toString());
        music.setMusicSinger(query.value(2).toString());
        music.setMusicAlbum(query.value(3).toString());
        music.setMusicUrl(QUrl::fromLocalFile(query.value(4).toString()));
        music.setMusicDuration(query.value(5).toLongLong());
        music.setIsLike(query.value(6).toBool());
        music.setIsHistory(query.value(7).toBool());
        musicList.push_back(music);

        musicPaths.insert(music.getMusicUrl().toLocalFile());
    }
}

void MusicList::writeToDB()
{
    for(auto music : musicList)
    {
        music.InsertMusicToDB();
    }
}


