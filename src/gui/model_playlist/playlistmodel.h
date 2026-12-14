#ifndef PLAYLISTMODEL_H
#define PLAYLISTMODEL_H

#include <QAbstractTableModel>
#include <QList>
#include <QUrl>
#include <QTime>

#include "struct_model.h"


class PlaylistModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    enum Column {
        ColTitle = 0,
        ColDuration = 1,
        ColRemove = 2,
        ColCount = 3
    };

    explicit PlaylistModel(QObject *parent = nullptr);

    int currentPlayingRow() const;
    bool setCurrentPlayingRow(int row);

    // --- Обязательные методы ---
    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;

    // --- Drag & Drop для перемещения строк ---
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    Qt::DropActions supportedDropActions() const override;
    QStringList mimeTypes() const override;
    QMimeData *mimeData(const QModelIndexList &indexes) const override;
    bool canDropMimeData(const QMimeData *data, Qt::DropAction,
                         int, int, const QModelIndex &) const override;
    bool dropMimeData(const QMimeData *data, Qt::DropAction,
                      int row, int, const QModelIndex &parent) override;

    // --- Публичный API ---
    void addItem(const PlaylistItem &item);
    void removeRow(int row);
    const PlaylistItem &itemAt(int row) const;
    const QList<PlaylistItem> &items() const;
    void clear();

private:
    QList<PlaylistItem> items_;
    int playingRow_{-1};
};

#endif // PLAYLISTMODEL_H
