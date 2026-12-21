#include "helpwidget.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVBoxLayout>
#include <QTabWidget>
#include <QTextBrowser>
#include <QPushButton>
#include <QDebug>

HelpWidget::HelpWidget(QWidget *parent) : QDialog(parent)
{

}

HelpWidget::~HelpWidget()
{

}

void HelpWidget::init()
{
    setWindowTitle("Справка");
    resize(750, 550);

    QVBoxLayout* layout = new QVBoxLayout(this);
    QTabWidget* tabs = new QTabWidget(this);

    QTextBrowser* commandsBrowser = new QTextBrowser(tabs);
    commandsBrowser->setHtml(commandsHtml());
    tabs->addTab(commandsBrowser, "Голосовые команды");

    QTextBrowser* hotkeysBrowser = new QTextBrowser(tabs);
    hotkeysBrowser->setHtml(hotkeysHtml());
    tabs->addTab(hotkeysBrowser, "Горячие клавиши");

    layout->addWidget(tabs);

    QPushButton* closeBtn = new QPushButton("Закрыть", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);
}

QString HelpWidget::commandsHtml()
{
    // --- Голосовые команды ---
    QString commandsHtml;
    QFile file("resources/commands.json");
    if (file.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        QJsonArray arr = doc.object().value("commands").toArray();

        commandsHtml = "<h2>Голосовые команды</h2>";
        commandsHtml += "<table border='1' cellpadding='6' cellspacing='0' width='100%'>";
        commandsHtml += "<tr><th>Команда</th><th>Описание</th><th>Примеры</th></tr>";

        for (const QJsonValue& v : arr) {
            QJsonObject obj = v.toObject();
            QString name = obj.value("command").toString();
            QString desc = obj.value("description").toString();

            QStringList examples;
            for (const QJsonValue& e : obj.value("examples").toArray())
                examples << e.toString();
            if (examples.isEmpty()) {
                for (const QJsonValue& p : obj.value("phrases").toArray())
                    examples << p.toString();
            }

            commandsHtml += QString("<tr><td><b>%1</b></td><td>%2</td><td>%3</td></tr>")
                                .arg(name, desc, examples.join(", "));
        }
        commandsHtml += "</table>";
    }
    else {
        commandsHtml = "<p>Не удалось открыть commands.json</p>";
    }
    return commandsHtml;
}

QString HelpWidget::hotkeysHtml()
{
    QList<gui::HotkeyInfo> hotkeys;

    QFile file("resources/hotkeys.json");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Не удалось открыть hotkeys.json";
        return {};
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonArray arr = doc.object().value("hotkeys").toArray();

    for (const QJsonValue& v : arr) {
        QJsonObject obj = v.toObject();
        gui::HotkeyInfo info;
        info.action = obj.value("action").toString();
        info.shortcut = obj.value("shortcut").toString();
        hotkeys.append(info);
    }

    // --- Горячие клавиши ---
    QString hotkeysHtml = "<h2>Горячие клавиши</h2>";
    hotkeysHtml += "<table border='1' cellpadding='6' cellspacing='0' width='100%'>";
    hotkeysHtml += "<tr><th>Действие</th><th>Клавиша</th></tr>";
    for (const auto& hk : hotkeys) {
        hotkeysHtml += QString("<tr><td>%1</td><td><b>%2</b></td></tr>")
                           .arg(hk.action, hk.shortcut);
    }
    hotkeysHtml += "</table>";
    return hotkeysHtml;
}
