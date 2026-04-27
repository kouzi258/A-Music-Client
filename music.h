#ifndef MUSIC_H
#define MUSIC_H


#include<QUrl>

class Music
{
public:
    Music();
    Music(QUrl url);
    void setMusicId(const QString& musicId);
    void setMusicName(const QString& musicName);
    void setMusicSinger(const QString& musicSinger);
    void setMusicAlbum(const QString& musicAlbumn);
    void setMusicDuration(qint64 duration);
    void setIsLike(bool isLike);
    void setIsHistory(bool isHistory);
    void setMusicUrl(QUrl musicUrl);

    QString getMusicName()const;
    QString getMusicSinger()const;
    QString getMusicAlbum()const;
    qint64 getMusicDuration()const;
    bool getIsLike()const;
    bool getIsHistory()const;
    QUrl getMusicUrl()const;
    QString getMusicId()const;

    QString getLrcFilePath()const;
    void InsertMusicToDB();

private:
    void parseMediaMetaMusic();

private:
    QString musicId;
    QString musicName;
    QString musicSinger;
    QString musicAlbumn;
    qint64 duration;
    bool isLike;
    bool isHistory;
    QUrl musicUrl;
};

#endif // MUSIC_H
