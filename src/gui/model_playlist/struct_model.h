#ifndef STRUCT_MODEL_H
#define STRUCT_MODEL_H

#include <QUrl>
#include <QTime>

struct PlaylistItem {
    QString title;
    QUrl url;      // путь к файлу
    QTime duration; // длительность
};


#endif // STRUCT_MODEL_H
