#ifndef DEFINITIONS_H
#define DEFINITIONS_H

#include <QSet>
#include <QString>
#include <QObject>
#include <QDebug>
#include <QThread>
#include <QTime>
#include <QApplication>
#include <QDir>


enum MediaWindow_State {
    STATE_EMBEDDED = 0,   // Встроен в layout
    STATE_FLOATED = 1,    // Свободное окно с рамкой
    STATE_FULLSCREEN = 2  // Полноэкранный режим
};



static QString ini_path(){
    return QDir::homePath() + "/.config/" + QApplication::organizationName() + "/" + QApplication::applicationName() + "/" + QApplication::applicationName() + ".conf";
}

static QString db_path(){
    return QDir::homePath() + "/.config/" + QApplication::organizationName() + "/" + QApplication::applicationName() + "/" + QApplication::applicationName() + ".db";
}

static void msg(const QString& message, QObject* obj){
    if(obj)
        qDebug()<< QTime::currentTime().toString("HH:mm:ss.ms") << obj->objectName() << "--" << QThread::currentThreadId() << "--" << message;
    else
        qDebug()<< QTime::currentTime().toString("HH:mm:ss.ms") << "Null" << "--" << QThread::currentThreadId() << "--" << message;
}

static QString qint64ToString(int64_t value){
    if(value <= 0)
        return "--:--";
    value /= 1000;
    QString h, m, s, ret;
    s = QString::number(value % 60);
    if(s.length() == 1)
        s = "0" + s;
    value /= 60;
    m = QString::number(value % 60);
    value /= 60;
    if(value != 0){
        if(m.length() == 1)
            m = "0" + m;
        h = QString::number(value);
        ret = h + ":";
    }
    ret += m + ":";
    ret += s;
    return ret;
}

static const QSet<QString> s_mediaExtensions = {
    // ---- Аудио ----
    "*.mp3",  "*.mp2",  "*.flac", "*.ogg",  "*.oga",  "*.ogx",  "*.opus",
    "*.spx",  "*.wav",  "*.m4a",  "*.m4b",  "*.wma",  "*.aac",  "*.ac3",
    "*.eac3", "*.dts",  "*.ape",  "*.alac", "*.aiff", "*.aif",  "*.aifc",
    "*.mka",  "*.mid",  "*.midi", "*.amr",  "*.au",   "*.snd",  "*.ra",
    "*.wv",   "*.tta",  "*.dsf",  "*.dff",  "*.caf",  "*.mpc",  "*.mpp",
    "*.tak",  "*.ofr",  "*.ofs",  "*.shn",  "*.voc",  "*.vqf",  "*.mod",
    "*.s3m",  "*.xm",   "*.it",

    // ---- Видео ----
    "*.mp4",  "*.m4v",   "*.mkv",  "*.avi",  "*.mov",  "*.wmv",  "*.webm",
    "*.flv",  "*.f4v",   "*.mpg",  "*.mpeg", "*.mpe",  "*.mpv",  "*.m1v",
    "*.m2v",  "*.m2p",   "*.m2t",  "*.m2ts", "*.mts",  "*.ts",   "*.vob",
    "*.ogv",  "*.ogm",   "*.3gp",  "*.3g2",  "*.asf",  "*.divx", "*.rm",
    "*.rmvb", "*.mxf",   "*.dv",   "*.tod",  "*.amv",  "*.nsv",
    "*.nut",  "*.wtv",   "*.ivf",  "*.roq",  "*.y4m",  "*.h264", "*.h265",
    "*.hevc", "*.mjp",   "*.mjpg", "*.mjpeg"
};

#endif // DEFINITIONS_H
