#include "commonpage.h"
#include "ui_commonpage.h"

#include "listitembox.h"
#include <QDebug>
#include <QFileDialog>
#include <QProcess>
#include <QMessageBox>
#include <QFileInfo>
#include <QFile>

CommonPage::CommonPage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::CommonPage)
{
    ui->setupUi(this);
    ui->pageMusicList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    connect(ui->playAllBtn, &QPushButton::clicked, this, [=](){

        emit playAll(pageType);
    });

    connect(ui->extractAudioBtn, &QPushButton::clicked, this, &CommonPage::on_extractAudioBtn_clicked);

    connect(ui->pageMusicList, &QListWidget::doubleClicked, this, [=](const QModelIndex &index){

        emit playMusicByIndex(this, index.row());
    });
}

CommonPage::~CommonPage()
{
    delete ui;
}

void CommonPage::setMusicListType(PageType pageType)
{
    this->pageType = pageType;
}

void CommonPage::setCommonPageUI(const QString &text, const QString &imagePath)
{
    ui->PageTittle->setText(text);

    ui->musicImageLabel->setPixmap(QPixmap(imagePath));
    ui->musicImageLabel->setScaledContents(true);
}

void CommonPage::addMusicToMusicPage(MusicList &musicList)
{

    musicOfPage.clear();

    for(auto music : musicList)
    {
        switch(pageType)
        {
        case LIKE_PAGE:
            if(music.getIsLike())
            {
                musicOfPage.push_back(music.getMusicId());
            }
            break;
        case LOCAL_PAGE:
            musicOfPage.push_back(music.getMusicId());
            break;
        case HISTORY_PAGE:
            if(music.getIsHistory())
            {
                 musicOfPage.push_back(music.getMusicId());
            }
            break;
        default:
            qDebug()<<"暂未支持";
        }
    }
}


void CommonPage::reFresh(MusicList &musicList)
{

    ui->pageMusicList->clear();


    addMusicToMusicPage(musicList);

    for(auto musicId : musicOfPage)
    {
        auto it = musicList.findMusicByMusicId(musicId);
        if(it == musicList.end())
            continue;

        ListItemBox* listItemBox = new ListItemBox(this);

        listItemBox->setMusicName(it->getMusicName());
        listItemBox->setMusicSinger(it->getMusicSinger());
        listItemBox->setMusicAlbum(it->getMusicAlbum());
        listItemBox->setLikeMusic(it->getIsLike());

        QListWidgetItem* item = new QListWidgetItem(ui->pageMusicList);
        item->setSizeHint(QSize(listItemBox->width(), listItemBox->height()));
        ui->pageMusicList->setItemWidget(item, listItemBox);

        connect(listItemBox, &ListItemBox::setIsLike, this, [=](bool isLike){

            emit updataLikeMusic(isLike, it->getMusicId());
        });
    }

    repaint();   
}

void CommonPage::addMusicToPlaylist(MusicList &musicList, QMediaPlaylist *playList)
{
    for(auto music : musicList)
    {
        switch(pageType)
        {
        case LIKE_PAGE:
            if(music.getIsLike())
            {
                playList->addMedia(music.getMusicUrl());
            }
            break;
        case LOCAL_PAGE:
            playList->addMedia(music.getMusicUrl());
            break;
        case HISTORY_PAGE:
            if(music.getIsHistory())
            {
                playList->addMedia(music.getMusicUrl());
            }
            break;
        default:
            qDebug()<<"未支持页面";
        }
    }
}

void CommonPage::setMusicImage(QPixmap pixmap)
{
    ui->musicImageLabel->setPixmap(pixmap);
    ui->musicImageLabel->setScaledContents(true);
}

QString CommonPage::getMusicIdByIndex(int index)
{
    if(index >= musicOfPage.size())
    {
        qDebug()<<"无此歌曲";
        return "";
    }
    return musicOfPage[index];
}

void CommonPage::on_extractAudioBtn_clicked()
{
    QString videoPath = QFileDialog::getOpenFileName(this, "选择视频文件", "", "视频文件 (*.mp4 *.mkv *.avi *.mov *.flv)");
    if (videoPath.isEmpty()) return;

    QString defaultName = QFileInfo(videoPath).baseName() + ".flac";
    QString audioPath = QFileDialog::getSaveFileName(this, "保存音频文件", defaultName, "音频文件 (*.flac *.mp3)");
    if (audioPath.isEmpty()) return;

    QString program = "ffmpeg";
    QStringList arguments;
    arguments << "-i" << videoPath << "-vn" << "-acodec" << "flac" << audioPath;

    QProcess process;
    process.start(program, arguments);
    process.waitForFinished(-1);

    if (QFile::exists(audioPath)) {
        QMessageBox::information(this, "提取成功", "音频已提取并保存到：" + audioPath);

    } else {
        QMessageBox::warning(this, "提取失败", "音频提取失败，请检查ffmpeg是否安装。");
    }
}
