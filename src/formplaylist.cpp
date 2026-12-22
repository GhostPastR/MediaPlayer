#include "formplaylist.h"
#include "ui_formplaylist.h"

#include <QFileDialog>
#include <QStandardPaths>
#include <QMouseEvent>
#include <QMessageBox>
#include <QDebug>

#include "gui/config_gui.h"
#include "gui/model_playlist/playlistmodel.h"
#include "gui/model_playlist/removebuttondelegate.h"
#include "gui/model_playlist/fullrowdropstyle.h"
#include "gui/model_playlist/playingrowdelegate.h"
#include "decoders/decoderworker.h"

const QString NameAddFolderButton = "addFolderButton";
const QString NameAddFilesButton = "addFilesButton";
const QString NameClearPlayListButton = "clearPlayList";

const QSize SizeIcon(16, 16);
const auto ColumnWidthRemove = 32;
const auto MinimumWidtPlayList = 250;

FormPlayList::FormPlayList(const std::vector<PlaylistItem> &playList, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FormPlayList)
{
    ui->setupUi(this);
    init(playList);
}

FormPlayList::~FormPlayList()
{
    delete ui;
}

void FormPlayList::priorItem()
{
    auto row = model_->currentPlayingRow();
    const auto flag = model_->setCurrentPlayingRow(row - 1);
    if(flag){
        if(row == -1){
            row = 0;
        }
        const auto &item = model_->itemAt(row);
        openFile(item.url.toString());
        playingRowDelegate_->setPlayingRow(row, ui->tvPlayList);
        ui->tvPlayList->resizeColumnsToContents();
    }
}

bool FormPlayList::nextItem()
{
    auto row = model_->currentPlayingRow();
    const auto flag = model_->setCurrentPlayingRow(row + 1);
    if(flag){
        if(row == -1){
            row = 0;
        }
        const auto &item = model_->itemAt(row);
        openFile(item.url.toString());
        playingRowDelegate_->setPlayingRow(row, ui->tvPlayList);
        ui->tvPlayList->resizeColumnsToContents();
    }
    return flag;
}

bool FormPlayList::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj != ui->tvPlayList->viewport()){
        return QWidget::eventFilter(obj, ev);
    }

    auto clearPressed = [this]() {
        if (pressedRow_ != -1) {
            pressedRow_ = -1;
            pressedOnRemove_ = false;
            removeDelegate_->setPressedRow(-1);
            ui->tvPlayList->viewport()->update();
        }
    };

    if (ev->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent *>(ev);
        if (me->button() == Qt::LeftButton) {
            QModelIndex idx = ui->tvPlayList->indexAt(me->pos());
            if (idx.isValid() && idx.column() == PlaylistModel::ColRemove) {
                pressedRow_ = idx.row();
                pressedOnRemove_ = true;
                removeDelegate_->setPressedRow(idx.row());
                ui->tvPlayList->viewport()->update();
                return true;   // съедаем: не начинаем drag, не выделяем
            }
        }
    }
    else if (ev->type() == QEvent::MouseMove) {
        if (pressedOnRemove_) {
            auto *me = static_cast<QMouseEvent *>(ev);
            // Если увели с крестика — сбрасываем нажатие
            QModelIndex idx = ui->tvPlayList->indexAt(me->pos());
            bool stillOn = idx.isValid()
                           && idx.row() == pressedRow_
                           && idx.column() == PlaylistModel::ColRemove;
            if (!stillOn) {
                clearPressed();
            }
            else {
                // Обновляем, если нужно (например, для плавности)
                removeDelegate_->setPressedRow(pressedRow_);
                ui->tvPlayList->viewport()->update();
            }
            return true;
        }
    }
    else if (ev->type() == QEvent::MouseButtonRelease) {
        if (pressedOnRemove_) {
            auto *me = static_cast<QMouseEvent *>(ev);
            QModelIndex idx = ui->tvPlayList->indexAt(me->pos());
            bool onSameCell = idx.isValid()
                              && idx.row() == pressedRow_
                              && idx.column() == PlaylistModel::ColRemove;
            int rowToRemove = pressedRow_;
            clearPressed();
            if (me->button() == Qt::LeftButton && onSameCell) {
                QMessageBox::StandardButton reply = QMessageBox::question(
                        this,
                        gui::TextMessageBoxTitleDelete,
                        gui::TextMessageBoxText,
                        QMessageBox::Yes | QMessageBox::No,
                        QMessageBox::No
                    );
                if (reply == QMessageBox::Yes) {
                    model_->removeRow(rowToRemove);
                    ui->tvPlayList->resizeColumnsToContents();
                    emit stopPlayback(model_->rowCount() == 0);
                }
            }
            return true;
        }
    }
    else if (ev->type() == QEvent::Leave) {
        // Ушли с viewport — сброс
        clearPressed();
    }

    return QWidget::eventFilter(obj, ev);
}

void FormPlayList::on_pbAdd_clicked()
{
    const auto path = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    const auto videoFormat = gui::VideoFormats.join(" ");
    const auto audioFormat = gui::AudioFormats.join(" ");
    const auto allFormat = videoFormat + " " + audioFormat;

    const auto mediaFile = QString("%1 (%2);; %3 (%4);; %5 (%6);; %7 (*.*)")
            .arg(gui::TextMediaFile)
            .arg(allFormat)
            .arg(gui::TextVideo)
            .arg(videoFormat)
            .arg(gui::TextAudio)
            .arg(audioFormat)
            .arg(gui::TextAllFile);

    const auto fileNames = QFileDialog::getOpenFileNames(
                this,
                gui::TextTitleOpenFileDialog,
                path,
                mediaFile,
                nullptr,
                QFileDialog::DontUseNativeDialog);
    if(fileNames.empty()){
        return;
    }
    addPlayList(fileNames);
}

void FormPlayList::on_pbAddFolder_clicked()
{
    addFolder();
}

void FormPlayList::init(const std::vector<PlaylistItem> &playList)
{
    ui->pbAddFolder->setObjectName(NameAddFolderButton);
    ui->pbAddFolder->setIcon(QIcon(gui::IconNameFolder));
    ui->pbAddFolder->setIconSize(SizeIcon);

    ui->pbAdd->setObjectName(NameAddFilesButton);
    ui->pbAdd->setIcon(QIcon(gui::IconNameAddPlaylist));
    ui->pbAdd->setIconSize(SizeIcon);

    ui->pbClear->setObjectName(NameClearPlayListButton);
    ui->pbClear->setIcon(QIcon(gui::IconNameClearPlaylist));
    ui->pbClear->setIconSize(SizeIcon);
    connect(ui->pbClear, &QPushButton::clicked, this, [this]() {
        model_->clear();
    });

    model_ = new PlaylistModel(this);
    ui->tvPlayList->setModel(model_);
    ui->tvPlayList->setStyle(new FullRowDropStyle(ui->tvPlayList->style()));

    // Внешний вид
    ui->tvPlayList->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tvPlayList->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tvPlayList->setShowGrid(false);
    ui->tvPlayList->horizontalHeader()->setVisible(false);
    ui->tvPlayList->verticalHeader()->setVisible(false);

    // Ставим делегат на колонку времени
    ui->tvPlayList->setItemDelegateForColumn(
        PlaylistModel::ColDuration, new DurationDelegate(ui->tvPlayList));
    // Режим ResizeToContents — колонка будет ровно по sizeHint делегата
    auto hHeader = ui->tvPlayList->horizontalHeader();
    hHeader->setSectionResizeMode(PlaylistModel::ColDuration, QHeaderView::ResizeToContents);
    hHeader->setSectionResizeMode( PlaylistModel::ColTitle, QHeaderView::Stretch);
    hHeader->setSectionResizeMode(PlaylistModel::ColDuration, QHeaderView::ResizeToContents);
    hHeader->setSectionResizeMode(PlaylistModel::ColRemove, QHeaderView::Fixed);
    hHeader->setStretchLastSection(false);
    ui->tvPlayList->setColumnWidth(PlaylistModel::ColRemove, ColumnWidthRemove);

    // Делегат для кнопки удаления
    removeDelegate_ = new RemoveButtonDelegate(ui->tvPlayList);
    ui->tvPlayList->viewport()->installEventFilter(this);
    ui->tvPlayList->setMouseTracking(true);
    connect(removeDelegate_, &RemoveButtonDelegate::repaintNeeded,
            ui->tvPlayList->viewport(), QOverload<>::of(&QWidget::update));
    playingRowDelegate_ = new PlayingRowDelegate(ui->tvPlayList);
    ui->tvPlayList->setItemDelegate(playingRowDelegate_);
    ui->tvPlayList->setItemDelegateForColumn(PlaylistModel::ColRemove, removeDelegate_);
    ui->tvPlayList->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // Drag & Drop
    ui->tvPlayList->setDragEnabled(true);
    ui->tvPlayList->setAcceptDrops(true);
    ui->tvPlayList->setDropIndicatorShown(true);
    ui->tvPlayList->setDragDropMode(QAbstractItemView::InternalMove);
    ui->tvPlayList->setDefaultDropAction(Qt::MoveAction);
    ui->tvPlayList->setMinimumWidth(MinimumWidtPlayList);

    // Двойной клик — воспроизвести
    connect(ui->tvPlayList, &QTableView::doubleClicked, this, [this](const QModelIndex &idx) {
        if (idx.column() == PlaylistModel::ColRemove){
            return;
        }
        model_->setCurrentPlayingRow(idx.row());
        const auto &item = model_->itemAt(idx.row());
        playingRowDelegate_->setPlayingRow(idx.row(), ui->tvPlayList);
        openFile(item.url.toString());
        ui->tvPlayList->resizeColumnsToContents();
    });

    connect(ui->tvPlayList, &QTableView::clicked, this, [this](const QModelIndex &idx) {
        if (idx.column() == PlaylistModel::ColRemove){
            model_->removeRow(idx.row());
            ui->tvPlayList->resizeColumnsToContents();
        }
    });

    for(const auto &i : playList){
        model_->addItem(i);
    }
    ui->tvPlayList->resizeColumnsToContents();
}

void FormPlayList::addPlayList(const QStringList &playList)
{
    bool flag = model_->items().empty();
    std::vector<PlaylistItem> temp;
    for(const auto &i : playList){
        auto duration = DecoderWorker::durationVideo(i);
        if(duration.has_value()){
            PlaylistItem item;
            item.url = QUrl(i);
            item.title = item.url.fileName();
            item.duration = QTime(0, 0).addSecs(duration.value());
            temp.push_back(std::move(item));
        }
    }
    for(const auto &i : temp){
        model_->addItem(i);
    }
    if(flag && !model_->items().empty()){
        model_->setCurrentPlayingRow(0);
        const auto &item = model_->itemAt(0);
        playingRowDelegate_->setPlayingRow(0, ui->tvPlayList);
        openFile(item.url.toString());
    }
    ui->tvPlayList->resizeColumnsToContents();
}

void FormPlayList::addFolder()
{
    QString dir = QFileDialog::getExistingDirectory(
                this,
                gui::TextDirect,
                QDir::homePath(),
                QFileDialog::ShowDirsOnly | QFileDialog::DontUseNativeDialog);
    if(dir.isEmpty()){
        return;
    }
    QDir directory(dir);
    auto mediaFiles = directory.entryList(gui::AllFormats, QDir::Files | QDir::NoDotAndDotDot);

    // Преобразуем в полные пути
    QStringList fullPaths;
    for (const auto& f : mediaFiles) {
        fullPaths << directory.absoluteFilePath(f);
    }
    addPlayList(fullPaths);
}
