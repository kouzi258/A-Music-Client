#include "qqmusic.h"

#include <QApplication>
#include <QSharedMemory>
#include <QMessageBox>

#if __has_include("m_mylog.h")
#include "m_mylog.h"
#define QQMUSIC_HAS_MYLOG 1
#else
#define QQMUSIC_HAS_MYLOG 0
#endif

namespace {

#if QQMUSIC_HAS_MYLOG
mylog::Logger::ptr InitClientLogger()
{
    auto logger = mylog::getLogger("qqmusic_client");
    if (logger)
    {
        return logger;
    }

    mylog::GlobalLoggerBuilder builder;
    builder.buildLoggerName("qqmusic_client");
    builder.buildLoggerType(mylog::Logger::Type::LOGGER_ASYNC);
    builder.buildLoggerLevel(mylog::LogLevel::value::INFO);
    builder.buildFormatter("%d{%Y-%m-%d %H:%M:%S} %p %c %f:%l %m%n");
    builder.buildSink<mylog::RollSink>("logs/qqmusic_", 10 * 1024 * 1024);
    return builder.build();
}
#endif

} // namespace

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

#if QQMUSIC_HAS_MYLOG
    auto logger = InitClientLogger();
    if (logger)
    {
        LOG_INFO(logger, "QQMusic client booting");
    }
#endif

    QSharedMemory sharedMemoty("QQMusic");

    if(sharedMemoty.attach())
    {
#if QQMUSIC_HAS_MYLOG
        if (logger)
        {
            LOG_WARN(logger, "QQMusic already running, startup aborted");
        }
#endif
        QMessageBox::information(nullptr, "QQMusic提示", "QQMusic已经在运行...");
        return 0;
    }

    sharedMemoty.create(1);

    QQMusic w;
    w.show();

#if QQMUSIC_HAS_MYLOG
    if (logger)
    {
        LOG_INFO(logger, "QQMusic main window shown");
    }
#endif

    return a.exec();
}
