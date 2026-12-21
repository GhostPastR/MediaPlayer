#ifndef STRUCT_MODEL_H
#define STRUCT_MODEL_H

#include <QUrl>
#include <QTime>

struct PlaylistItem {
    QString title;
    QUrl url;      // путь к файлу
    QTime duration; // длительность

    friend bool operator==(const PlaylistItem& first, const PlaylistItem& second) noexcept;
};

inline bool operator==(const PlaylistItem& first, const PlaylistItem& second) noexcept {
    return first.url == second.url;
}


#endif // STRUCT_MODEL_H
