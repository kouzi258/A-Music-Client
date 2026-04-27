#include "volumetool.h"
#include "ui_volumetool.h"

#include <QGraphicsDropShadowEffect>
#include <QPainter>
#include <QDebug>

VolumeTool::VolumeTool(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::VolumeTool),
    isMuted(false),
    volumeRatio(20)
{
    ui->setupUi(this);

    setWindowFlags(Qt::Popup | Qt::FramelessWindowHint|Qt::NoDropShadowWindowHint);

    setAttribute(Qt::WA_TranslucentBackground);

    QGraphicsDropShadowEffect *shadowEffect = new QGraphicsDropShadowEffect(this);
    shadowEffect->setColor("#646464");
    shadowEffect->setBlurRadius(10);
    shadowEffect->setOffset(0, 0);
    this->setGraphicsEffect(shadowEffect);

    ui->silenceBtn->setIcon(QIcon(":/images/volumn.png"));

    ui->volumeRatio->setText("20%");

    QRect rect = ui->outLine->geometry();

    ui->outLine->setGeometry(rect.x(), 180 - 36 + 25, rect.width(), 36);


    ui->silderBtn->move(ui->silderBtn->x(), ui->outLine->y() - ui->silderBtn->height()/2);

    connect(ui->silenceBtn, &QPushButton::clicked, this, &VolumeTool::onSilenceBtnClicked);

    ui->volumeBox->installEventFilter(this);
}

VolumeTool::~VolumeTool()
{
    delete ui;
}

void VolumeTool::paintEvent(QPaintEvent *event)
{
    (void)event;

    QPainter painter(this);


    painter.setPen(Qt::NoPen);


    painter.setBrush(QBrush(Qt::white));


    QPolygon polygon;
    QPoint a(10+10, 300);
    QPoint b(10+10+60, 300);
    QPoint c(10+10+30, 300+20);
    polygon.append(a);
    polygon.append(b);
    polygon.append(c);

    painter.drawPolygon(polygon);

}

bool VolumeTool::eventFilter(QObject *watched, QEvent *event)
{
    if(ui->volumeBox == watched)
    {

        if(event->type() == QEvent::MouseButtonPress)
        {

            calcVolume();
        }
        else if(event->type() == QEvent::MouseButtonRelease)
        {

            emit setMusicVolume(volumeRatio);
        }
        else if(event->type() == QEvent::MouseMove)
        {

            calcVolume();
            emit setMusicVolume(volumeRatio);
        }

        return true;
    }

    return QObject::eventFilter(watched, event);
}

void VolumeTool::calcVolume()
{

    int height = ui->volumeBox->mapFromGlobal(QCursor().pos()).y();


    height = height < 25? 25:height;
    height = height > 205? 205 : height;


    ui->outLine->setGeometry(ui->outLine->x(), height, ui->outLine->width(), 205-height);


    ui->silderBtn->move(ui->silderBtn->x(), ui->outLine->y() - ui->silderBtn->height()/2);


    volumeRatio = (int)(ui->outLine->height()/(float)180*100);

    ui->volumeRatio->setText(QString::number(volumeRatio)+"%");
}

void VolumeTool::onSilenceBtnClicked()
{
    isMuted = !isMuted;

    if(isMuted)
    {

        ui->silenceBtn->setIcon(QIcon(":/images/silent.png"));
    }
    else
    {

        ui->silenceBtn->setIcon(QIcon(":/images/volumn.png"));
    }



    emit setMusicMuted(isMuted);
}



