#include "playlistmodel.h"

#include <QMimeData>
#include <QColor>

PlaylistModel::PlaylistModel(QObject *parent) : QAbstractTableModel(parent) {

}

int PlaylistModel::currentPlayingRow() const
{
    return playingRow_;
}

bool PlaylistModel::setCurrentPlayingRow(int row)
{
    if(row < 0 || row >= items_.size()){
        return false;
    }
    if (row == playingRow_){
        return false;
    }
    int old = playingRow_;
    playingRow_ = row;
    // Обновляем старую и новую строку
    if (old >= 0 && old < items_.size()){
        emit dataChanged(index(old, 0), index(old, ColCount - 1));
    }
    if (playingRow_ >= 0 && playingRow_ < items_.size()){
        emit dataChanged(index(playingRow_, 0),
                         index(playingRow_, ColCount - 1));
    }
    return true;
}

// --- Обязательные методы ---
int PlaylistModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : items_.size();
}

int PlaylistModel::columnCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : ColCount;
}

QVariant PlaylistModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid()){
        return {};
    }
    const PlaylistItem &it = items_.at(index.row());
    const bool isPlaying = (index.row() == playingRow_);
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColTitle:
            return it.title;
        case ColDuration:
            return it.duration.toString("hh:mm:ss");
        }
    }
    if (role == Qt::TextAlignmentRole && index.column() == ColDuration){
        return int(Qt::AlignCenter);
    }
    // --- Роль для цвета текста «играющего» трека ---
    if (role == Qt::ForegroundRole && isPlaying && index.column() != ColRemove){
        return QColor("#4FACFE");   // акцентный цвет (как градиент play)
    }

    // --- Роль для фона «играющего» трека ---
    if (role == Qt::BackgroundRole && isPlaying && index.column() != ColRemove){
        return QColor("#1e2d3a");   // мягкий акцентный фон
    }
    if (role == Qt::UserRole + 1){ // Или enum { IsPlayingRole = Qt::UserRole + 1 };
        return (index.row() == playingRow_);
    }
    return {};
}

// --- Drag & Drop для перемещения строк ---
Qt::ItemFlags PlaylistModel::flags(const QModelIndex &index) const {
    if (!index.isValid()){
        return Qt::ItemIsDropEnabled;
    }
    Qt::ItemFlags f = Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled;
    // Запретим перетаскивать строку, взявшись за кнопку удаления
    if (index.column() == ColRemove){
        f &= ~Qt::ItemIsDragEnabled;
    }
    return f;
}

Qt::DropActions PlaylistModel::supportedDropActions() const {
    return Qt::MoveAction;
}

QStringList PlaylistModel::mimeTypes() const {
    return { "application/x-playlist-row" };
}

QMimeData *PlaylistModel::mimeData(const QModelIndexList &indexes) const {
    if (indexes.isEmpty()){
        return nullptr;
    }
    int row = indexes.first().row();
    auto *mime = new QMimeData;
    mime->setData("application/x-playlist-row", QByteArray::number(row));
    return mime;
}
bool PlaylistModel::canDropMimeData(const QMimeData *data, Qt::DropAction,
                     int, int, const QModelIndex &) const {
    return data && data->hasFormat("application/x-playlist-row");
}

bool PlaylistModel::dropMimeData(const QMimeData *data, Qt::DropAction,
                  int row, int, const QModelIndex &parent) {
    if (!canDropMimeData(data, Qt::MoveAction, row, 0, parent)){
        return false;
    }

    int from = data->data("application/x-playlist-row").toInt();
    // Если бросили на пустое место — в конец
    if (row == -1){
        row = items_.size();
    }
    if (row == from || row == from + 1){
        return false; // нет перемещения
    }

    beginMoveRows({}, from, from, {}, row > from ? row : row);
    items_.move(from, row > from ? row - 1 : row);
    endMoveRows();
    // Корректируем индекс играющего трека
    if (playingRow_ == from) {
        playingRow_ = (row > from) ? row - 1 : row;
    } else if (from < playingRow_ && row > playingRow_) {
        playingRow_--;
    } else if (from > playingRow_ && row <= playingRow_) {
        playingRow_++;
    }
    if (playingRow_ >= 0 && playingRow_ < items_.size())
        emit dataChanged(index(playingRow_, 0),
                         index(playingRow_, ColCount - 1));
    return true;
}

// --- Публичный API ---
void PlaylistModel::addItem(const PlaylistItem &item) {
    auto it = std::find(items_.begin(), items_.end(), item);
    if(it != items_.end()){
        return;
    }
    beginInsertRows({}, items_.size(), items_.size());
    items_.append(item);
    endInsertRows();
}

void PlaylistModel::removeRow(int row) {
    if (row < 0 || row >= items_.size()){
        return;
    }
    beginRemoveRows({}, row, row);
    items_.removeAt(row);
    endRemoveRows();

    if (row == playingRow_) {
        playingRow_ = -1;
    }
    else if (row < playingRow_) {
        // Если удалили трек выше играющего — сдвигаем индекс
        playingRow_--;
        emit dataChanged(index(playingRow_, 0),
                         index(playingRow_, ColCount - 1));
    }
}
const PlaylistItem &PlaylistModel::itemAt(int row) const {
    return items_.at(row);
}

const QList<PlaylistItem> &PlaylistModel::items() const {
    return items_;
}

void PlaylistModel::clear()
{
    if (items_.isEmpty()){
        return;
    }
    beginResetModel();
    if((playingRow_ == -1) || (playingRow_ >= items_.size())){
        items_.clear();
    }
    else{
        auto item = items_.at(playingRow_);
        items_.clear();
        items_.append(std::move(item));
        playingRow_ = 0;
    }
    endResetModel();
}
