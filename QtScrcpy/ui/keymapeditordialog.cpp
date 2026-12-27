#include "keymapeditordialog.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QKeySequence>
#include <QLineEdit>
#include <QPainter>
#include <QFont>
#include <QColor>
#include <QBrush>
#include <QPen>
#include <QSet>
#include <QFileInfo>
#include <QJsonParseError>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QMap>

namespace {
const qreal CanvasWidth = 1000.0;
const qreal CanvasHeight = 462.0;
const int KindRole = Qt::UserRole + 1;
const int KeyRole = Qt::UserRole + 2;
const int NodeIdRole = Qt::UserRole + 3;
const int EndpointRole = Qt::UserRole + 4;
int nextDragNodeId = 1;

QString qtKeyName(const QString &text)
{
    QString value = text.trimmed();
    if (value.isEmpty()) return QString();
    // Imported QtScrcpy scripts already store enum names such as Key_A.
    if (value.startsWith("Key_")) return value;
    if (value.size() == 1 && value.at(0).isLetterOrNumber())
        return QString("Key_%1").arg(value.toUpper());
    if (value.compare("Space", Qt::CaseInsensitive) == 0) return "Key_Space";
    if (value.compare("Shift", Qt::CaseInsensitive) == 0) return "Key_Shift";
    if (value.compare("Ctrl", Qt::CaseInsensitive) == 0) return "Key_Control";
    if (value.compare("Alt", Qt::CaseInsensitive) == 0) return "Key_Alt";
    if (value.compare("Tab", Qt::CaseInsensitive) == 0) return "Key_Tab";
    if (value.compare("Enter", Qt::CaseInsensitive) == 0) return "Key_Return";
    if (value.compare("LeftButton", Qt::CaseInsensitive) == 0) return "LeftButton";
    if (value.compare("RightButton", Qt::CaseInsensitive) == 0) return "RightButton";
    return QString("Key_%1").arg(value);
}
}

KeyMapEditorDialog::KeyMapEditorDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Free Fire MAX — Tap & Drag HUD Mapper"));
    resize(1180, 760);
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, CanvasWidth, CanvasHeight);
    m_scene->setBackgroundBrush(QColor("#17212b"));
    m_view = new QGraphicsView(m_scene, this);
    m_view->setMinimumSize(900, 416);
    m_view->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    m_view->setDragMode(QGraphicsView::RubberBandDrag);
    m_view->setBackgroundBrush(QColor("#17212b"));

    auto *root = new QVBoxLayout(this);
    auto *hint = new QLabel(tr("Drag TAP markers onto HUD buttons. Each DRAG mapping has movable START and END handles; place both on the exact swipe path. Move the EMOTE and RELOAD markers onto those HUD buttons. Hold T to trigger emote, then reload, then forward movement; release T to stop moving. Load a HUD screenshot for precise placement."), this);
    hint->setWordWrap(true);
    root->addWidget(hint);
    root->addWidget(m_view, 1);

    auto *aimBox = new QGroupBox(tr("Headshot / camera precision"), this);
    auto *aimLayout = new QFormLayout(aimBox);
    m_aimSpeedX = new QDoubleSpinBox(aimBox);
    m_aimSpeedX->setRange(0.001, 100.0);
    m_aimSpeedX->setSingleStep(0.05);
    m_aimSpeedX->setDecimals(3);
    m_aimSpeedX->setValue(2.2);
    m_aimSpeedX->setSuffix(tr(" ×"));
    m_aimSpeedY = new QDoubleSpinBox(aimBox);
    m_aimSpeedY->setRange(0.001, 100.0);
    m_aimSpeedY->setSingleStep(0.05);
    m_aimSpeedY->setDecimals(3);
    m_aimSpeedY->setValue(1.15);
    m_aimSpeedY->setSuffix(tr(" ×"));
    aimLayout->addRow(tr("Horizontal ratio (higher = slower)"), m_aimSpeedX);
    aimLayout->addRow(tr("Vertical ratio (higher = slower)"), m_aimSpeedY);
    auto *precisionPreset = new QPushButton(tr("Precision preset"), aimBox);
    auto *balancedPreset = new QPushButton(tr("Balanced preset"), aimBox);
    auto *fastPreset = new QPushButton(tr("Fast drag preset"), aimBox);
    auto *presetRow = new QHBoxLayout;
    presetRow->addWidget(precisionPreset);
    presetRow->addWidget(balancedPreset);
    presetRow->addWidget(fastPreset);
    aimLayout->addRow(tr("Presets"), presetRow);
    connect(precisionPreset, &QPushButton::clicked, this, [this]() { m_aimSpeedX->setValue(3.5); m_aimSpeedY->setValue(2.0); });
    connect(balancedPreset, &QPushButton::clicked, this, [this]() { m_aimSpeedX->setValue(2.2); m_aimSpeedY->setValue(1.15); });
    connect(fastPreset, &QPushButton::clicked, this, [this]() { m_aimSpeedX->setValue(1.4); m_aimSpeedY->setValue(1.0); });
    root->addWidget(aimBox);

    auto *tools = new QHBoxLayout;
    auto addButton = [tools, this](const QString &label, const char *slot) {
        auto *button = new QPushButton(label, this);
        tools->addWidget(button);
        connect(button, SIGNAL(clicked()), this, slot);
    };
    addButton(tr("Add tap"), SLOT(addTap()));
    addButton(tr("Add drag"), SLOT(addDrag()));
    addButton(tr("Add WASD joystick"), SLOT(addJoystick()));
    addButton(tr("Add Emote → Reload hold combo"), SLOT(addHoldCombo()));
    addButton(tr("Load HUD screenshot"), SLOT(loadBackground()));
    addButton(tr("Import mapping JSON"), SLOT(importMapping()));
    addButton(tr("Change selected key"), SLOT(assignSelectedKey()));
    addButton(tr("Delete selected"), SLOT(deleteSelected()));
    root->addLayout(tools);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &KeyMapEditorDialog::saveAndClose);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    addNode("joystick", "WASD", QPointF(0.13, 0.16));
    addNode("tap", "Space", QPointF(0.20, 0.88));
    addNode("tap", "C", QPointF(0.08, 0.90));
    addNode("tap", "E", QPointF(0.78, 0.30));
    addNode("tap", "R", QPointF(0.50, 0.06));
    addNode("tap", "F", QPointF(0.73, 0.50));
    addNode("tap", "LeftButton", QPointF(0.85, 0.77));
    addNode("tap", "RightButton", QPointF(0.76, 0.70));
    addNode("tap", "Shift", QPointF(0.06, 0.81));
    addNode("tap", "Z", QPointF(0.83, 0.93));
    addNode("tap", "Tab", QPointF(0.03, 0.78));
    addNode("tap", "4", QPointF(0.03, 0.67));
    addNode("tap", "3", QPointF(0.12, 0.42));
    addNode("macro-emote", "EMOTE", QPointF(0.61, 0.58));
    addNode("macro-reload", "RELOAD", QPointF(0.85, 0.77));
}

QGraphicsRectItem *KeyMapEditorDialog::addNode(const QString &kind, const QString &key, const QPointF &normalizedPos)
{
    const QSizeF size = kind == "joystick" ? QSizeF(92, 92) : QSizeF(72, 48);
    auto *item = m_scene->addRect(QRectF(-size.width()/2, -size.height()/2, size.width(), size.height()),
                                  QPen(QColor("#e5f3ff"), 2), QBrush(QColor(25, 110, 170, 210)));
    item->setFlags(QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsSelectable | QGraphicsItem::ItemSendsGeometryChanges);
    item->setPos(normalizedPos.x() * CanvasWidth, normalizedPos.y() * CanvasHeight);
    item->setData(KindRole, kind);
    item->setData(KeyRole, key);
    const QString nodeLabel = kind == "joystick" ? "W A S D" :
        (kind == "drag-start" ? QString("START %1").arg(key) :
         (kind == "drag-end" ? QString("END %1").arg(key) : key));
    auto *label = m_scene->addText(nodeLabel);
    label->setDefaultTextColor(Qt::white);
    label->setFont(QFont("Arial", 10, QFont::Bold));
    label->setPos(item->pos().x() - label->boundingRect().width()/2,
                  item->pos().y() - label->boundingRect().height()/2);
    label->setData(KindRole, "label");
    label->setParentItem(item);
    label->setPos(-label->boundingRect().width()/2, -label->boundingRect().height()/2);
    return item;
}

void KeyMapEditorDialog::addTap()
{
    const QString key = QInputDialog::getText(this, tr("New tap mapping"), tr("Keyboard key:"), QLineEdit::Normal, "E");
    if (!key.trimmed().isEmpty()) addNode("tap", key.trimmed(), QPointF(0.5, 0.5));
}

void KeyMapEditorDialog::addDrag()
{
    const QString key = QInputDialog::getText(this, tr("New drag mapping"), tr("Keyboard key:"), QLineEdit::Normal, "G");
    if (!key.trimmed().isEmpty()) {
        const int nodeId = nextDragNodeId++;
        auto *start = addNode("drag-start", key.trimmed(), QPointF(0.50, 0.65));
        auto *end = addNode("drag-end", key.trimmed(), QPointF(0.50, 0.35));
        start->setData(NodeIdRole, nodeId);
        start->setData(EndpointRole, "start");
        end->setData(NodeIdRole, nodeId);
        end->setData(EndpointRole, "end");
    }
}

void KeyMapEditorDialog::addJoystick()
{
    addNode("joystick", "WASD", QPointF(0.13, 0.16));
}

void KeyMapEditorDialog::addHoldCombo()
{
    const auto items = m_scene->items();
    for (QGraphicsItem *item : items) {
        if (item->parentItem()) continue;
        const QString kind = item->data(KindRole).toString();
        if (kind == "macro-emote" || kind == "macro-reload") {
            m_scene->removeItem(item);
            delete item;
        }
    }
    addNode("macro-emote", "EMOTE", QPointF(0.61, 0.58));
    addNode("macro-reload", "RELOAD", QPointF(0.85, 0.77));
}

void KeyMapEditorDialog::loadBackground()
{
    const QString file = QFileDialog::getOpenFileName(this, tr("Choose HUD screenshot"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp)"));
    if (file.isEmpty()) return;
    QPixmap pixmap(file);
    if (pixmap.isNull()) {
        QMessageBox::warning(this, tr("Image error"), tr("The selected image could not be loaded."));
        return;
    }
    const auto items = m_scene->items();
    for (QGraphicsItem *item : items) {
        if (item->data(KindRole).toString() == "background") {
            m_scene->removeItem(item);
            delete item;
        }
    }
    auto *background = m_scene->addPixmap(pixmap.scaled(CanvasWidth, CanvasHeight, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    background->setZValue(-1000);
    background->setData(KindRole, "background");
}

void KeyMapEditorDialog::assignSelectedKey()
{
    const auto selected = m_scene->selectedItems();
    if (selected.isEmpty()) return;
    auto *item = dynamic_cast<QGraphicsRectItem *>(selected.first());
    if (!item) return;
    const QString kind = item->data(KindRole).toString();
    if (kind == "joystick" || kind.startsWith("macro-") || kind == "drag-end") return;
    const QString key = QInputDialog::getText(this, tr("Change key"), tr("Keyboard key:"), QLineEdit::Normal, item->data(KeyRole).toString());
    if (key.trimmed().isEmpty()) return;
    item->setData(KeyRole, key.trimmed());
    auto updateLabel = [](QGraphicsRectItem *target, const QString &labelText) {
        if (!target->childItems().isEmpty()) {
            if (auto *label = dynamic_cast<QGraphicsTextItem *>(target->childItems().first()))
                label->setPlainText(labelText);
        }
    };
    updateLabel(item, kind == "drag-start" ? QString("START %1").arg(key.trimmed()) : key.trimmed());
    if (kind == "drag-start") {
        const int nodeId = item->data(NodeIdRole).toInt();
        for (QGraphicsItem *candidate : m_scene->items()) {
            auto *paired = dynamic_cast<QGraphicsRectItem *>(candidate);
            if (paired && paired->data(KindRole).toString() == "drag-end" &&
                paired->data(NodeIdRole).toInt() == nodeId) {
                paired->setData(KeyRole, key.trimmed());
                updateLabel(paired, QString("END %1").arg(key.trimmed()));
            }
        }
    }
}

void KeyMapEditorDialog::importMapping()
{
    const QString fileName = QFileDialog::getOpenFileName(this, tr("Import QtScrcpy keymap"), QString(), tr("JSON files (*.json)"));
    if (fileName.isEmpty()) return;
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Import failed"), tr("Could not open the selected mapping file."));
        return;
    }
    if (!loadScript(QString::fromUtf8(file.readAll()))) return;
}

bool KeyMapEditorDialog::loadScript(const QString &script)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(script.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        QMessageBox::warning(this, tr("Invalid mapping"), tr("The selected file is not a valid QtScrcpy JSON keymap: %1").arg(parseError.errorString()));
        return false;
    }
    if (!document.object().value("switchKey").isString() || !document.object().value("keyMapNodes").isArray()) {
        QMessageBox::warning(this, tr("Invalid mapping"), tr("The JSON must contain a switchKey and a keyMapNodes array."));
        return false;
    }
    const auto existingItems = m_scene->items();
    for (QGraphicsItem *item : existingItems) {
        if (item->parentItem()) continue;
        if (item->data(KindRole).toString() != "background") {
            m_scene->removeItem(item);
            delete item;
        }
    }
    m_passthroughNodes = QJsonArray();
    const QJsonObject root = document.object();
    if (root.value("switchKey").isString()) m_switchKey = root.value("switchKey").toString();
    const QJsonObject mouseMove = root.value("mouseMoveMap").toObject();
    if (mouseMove.value("speedRatioX").isDouble()) m_aimSpeedX->setValue(mouseMove.value("speedRatioX").toDouble());
    else if (mouseMove.value("speedRatio").isDouble()) m_aimSpeedX->setValue(mouseMove.value("speedRatio").toDouble());
    if (mouseMove.value("speedRatioY").isDouble()) m_aimSpeedY->setValue(mouseMove.value("speedRatioY").toDouble());
    else if (mouseMove.value("speedRatio").isDouble()) m_aimSpeedY->setValue(mouseMove.value("speedRatio").toDouble() / 2.25);
    bool hasJoystick = false;
    bool hasMacro = false;
    const QJsonArray nodes = root.value("keyMapNodes").toArray();
    for (const QJsonValue &value : nodes) {
        if (!value.isObject()) continue;
        const QJsonObject node = value.toObject();
        const QString type = node.value("type").toString();
        const QString key = node.value("key").toString();
        if (type == "KMT_CLICK" && node.value("pos").isObject()) {
            const QJsonObject pos = node.value("pos").toObject();
            auto *tap = addNode("tap", key, QPointF(pos.value("x").toDouble(), pos.value("y").toDouble()));
            tap->setData(Qt::UserRole + 7, node.value("switchMap").toBool(false));
        } else if (type == "KMT_DRAG" && node.value("startPos").isObject() && node.value("endPos").isObject()) {
            const QJsonObject startPos = node.value("startPos").toObject();
            const QJsonObject endPos = node.value("endPos").toObject();
            const int nodeId = nextDragNodeId++;
            auto *start = addNode("drag-start", key, QPointF(startPos.value("x").toDouble(), startPos.value("y").toDouble()));
            auto *end = addNode("drag-end", key, QPointF(endPos.value("x").toDouble(), endPos.value("y").toDouble()));
            start->setData(NodeIdRole, nodeId);
            end->setData(NodeIdRole, nodeId);
        } else if (type == "KMT_STEER_WHEEL" && node.value("centerPos").isObject()) {
            const QJsonObject pos = node.value("centerPos").toObject();
            addNode("joystick", "WASD", QPointF(pos.value("x").toDouble(), pos.value("y").toDouble()));
            hasJoystick = true;
        } else if (type == "KMT_CLICK_MULTI" && key == "Key_T" && node.value("clickNodes").isArray()) {
            const QJsonArray clicks = node.value("clickNodes").toArray();
            if (clicks.size() >= 2 && clicks.at(0).toObject().value("pos").isObject() && clicks.at(1).toObject().value("pos").isObject()) {
                const QJsonObject first = clicks.at(0).toObject().value("pos").toObject();
                const QJsonObject second = clicks.at(1).toObject().value("pos").toObject();
                addNode("macro-emote", "EMOTE", QPointF(first.value("x").toDouble(), first.value("y").toDouble()));
                addNode("macro-reload", "RELOAD", QPointF(second.value("x").toDouble(), second.value("y").toDouble()));
                hasMacro = true;
            } else { m_passthroughNodes.append(node); }
        } else {
            m_passthroughNodes.append(node);
        }
    }
    if (!hasJoystick) addNode("joystick", "WASD", QPointF(0.13, 0.16));
    if (!hasMacro) {
        addNode("macro-emote", "EMOTE", QPointF(0.61, 0.58));
        addNode("macro-reload", "RELOAD", QPointF(0.85, 0.77));
    }
    return true;
}
void KeyMapEditorDialog::deleteSelected()
{
    const auto selected = m_scene->selectedItems();
    if (selected.isEmpty()) return;
    QSet<int> dragIds;
    for (QGraphicsItem *item : selected) {
        const QString kind = item->data(KindRole).toString();
        if (kind == "drag-start" || kind == "drag-end")
            dragIds.insert(item->data(NodeIdRole).toInt());
    }
    const auto allItems = m_scene->items();
    for (QGraphicsItem *item : allItems) {
        if (item->parentItem()) continue;
        const QString kind = item->data(KindRole).toString();
        const bool pairedDrag = (kind == "drag-start" || kind == "drag-end") &&
            dragIds.contains(item->data(NodeIdRole).toInt());
        if (selected.contains(item) || pairedDrag) {
            m_scene->removeItem(item);
            delete item;
        }
    }
}

QJsonObject KeyMapEditorDialog::buildScript() const
{
    QJsonObject root;
    root.insert("switchKey", m_switchKey);
    QJsonObject mouseMove;
    mouseMove.insert("startPos", QJsonObject{{"x", 0.78}, {"y", 0.76}});
    mouseMove.insert("speedRatioX", m_aimSpeedX ? m_aimSpeedX->value() : 2.2);
    mouseMove.insert("speedRatioY", m_aimSpeedY ? m_aimSpeedY->value() : 1.15);
    root.insert("mouseMoveMap", mouseMove);

    QJsonArray nodes;
    const auto items = m_scene->items(Qt::AscendingOrder);
    bool hasJoystick = false;
    bool hasEmoteStep = false;
    bool hasReloadStep = false;
    QPointF emotePos;
    QPointF reloadPos;
    QMap<int, QPointF> dragStarts;
    QMap<int, QPointF> dragEnds;
    QMap<int, QString> dragKeys;
    for (QGraphicsItem *graphicsItem : items) {
        auto *item = dynamic_cast<QGraphicsRectItem *>(graphicsItem);
        if (!item) continue;
        const QString kind = item->data(KindRole).toString();
        if (kind.isEmpty() || kind == "background") continue;
        const QPointF p(item->pos().x() / CanvasWidth, item->pos().y() / CanvasHeight);
        if (kind == "macro-emote") {
            emotePos = p;
            hasEmoteStep = true;
        } else if (kind == "macro-reload") {
            reloadPos = p;
            hasReloadStep = true;
        } else if (kind == "joystick") {
            if (hasJoystick) continue;
            hasJoystick = true;
            QJsonObject node{{"comment", "WASD movement joystick"}, {"type", "KMT_STEER_WHEEL"},
                             {"centerPos", QJsonObject{{"x", p.x()}, {"y", p.y()}}},
                             {"leftKey", "Key_A"}, {"rightKey", "Key_D"}, {"upKey", "Key_W"}, {"downKey", "Key_S"},
                             {"leftOffset", 0.07}, {"rightOffset", 0.07}, {"upOffset", 0.07}, {"downOffset", 0.07}};
            nodes.append(node);
        } else if (kind == "tap") {
            const QString key = qtKeyName(item->data(KeyRole).toString());
            if (key.isEmpty()) continue;
            nodes.append(QJsonObject{{"comment", "Visual tap mapping"}, {"type", "KMT_CLICK"}, {"key", key},
                                     {"pos", QJsonObject{{"x", p.x()}, {"y", p.y()} }}, {"switchMap", item->data(Qt::UserRole + 7).toBool(false)}});
        } else if (kind == "drag-start") {
            const int nodeId = item->data(NodeIdRole).toInt();
            dragStarts.insert(nodeId, p);
            dragKeys.insert(nodeId, qtKeyName(item->data(KeyRole).toString()));
        } else if (kind == "drag-end") {
            dragEnds.insert(item->data(NodeIdRole).toInt(), p);
        }
    }
    for (auto it = dragStarts.constBegin(); it != dragStarts.constEnd(); ++it) {
        const int nodeId = it.key();
        if (!dragEnds.contains(nodeId)) continue;
        const QString key = dragKeys.value(nodeId);
        if (key.isEmpty()) continue;
        const QPointF start = it.value();
        const QPointF end = dragEnds.value(nodeId);
        nodes.append(QJsonObject{{"comment", "Visual drag mapping"}, {"type", "KMT_DRAG"}, {"key", key},
                                 {"startPos", QJsonObject{{"x", start.x()}, {"y", start.y()} }},
                                 {"endPos", QJsonObject{{"x", end.x()}, {"y", end.y()} }},
                                 {"dragSpeed", 1.0}});
    }
    if (hasEmoteStep && hasReloadStep) {
        QJsonArray clickNodes;
        clickNodes.append(QJsonObject{{"delay", 0}, {"pos", QJsonObject{{"x", emotePos.x()}, {"y", emotePos.y()}}}});
        clickNodes.append(QJsonObject{{"delay", 220}, {"pos", QJsonObject{{"x", reloadPos.x()}, {"y", reloadPos.y()}}}});
        nodes.append(QJsonObject{{"comment", "Hold T: emote then reload; forward movement begins while T remains held"},
                                 {"type", "KMT_CLICK_MULTI"}, {"key", "Key_T"}, {"clickNodes", clickNodes}});
    }
    for (const QJsonValue &extraNode : m_passthroughNodes) {
        if (extraNode.isObject()) nodes.append(extraNode);
    }
    if (!hasJoystick) {
        nodes.append(QJsonObject{{"comment", "WASD movement joystick"}, {"type", "KMT_STEER_WHEEL"},
                                 {"centerPos", QJsonObject{{"x", 0.13}, {"y", 0.16}}},
                                 {"leftKey", "Key_A"}, {"rightKey", "Key_D"}, {"upKey", "Key_W"}, {"downKey", "Key_S"},
                                 {"leftOffset", 0.07}, {"rightOffset", 0.07}, {"upOffset", 0.07}, {"downOffset", 0.07}});
    }
    root.insert("keyMapNodes", nodes);
    return root;
}

void KeyMapEditorDialog::saveAndClose()
{
    for (QGraphicsItem *graphicsItem : m_scene->items()) {
        if (graphicsItem->parentItem()) continue;
        const QString kind = graphicsItem->data(KindRole).toString();
        if (kind.isEmpty() || kind == "background") continue;
        const QPointF normalized(graphicsItem->pos().x() / CanvasWidth,
                                 graphicsItem->pos().y() / CanvasHeight);
        if (normalized.x() < 0.0 || normalized.x() > 1.0 ||
            normalized.y() < 0.0 || normalized.y() > 1.0) {
            QMessageBox::warning(this, tr("Control outside screen"),
                                 tr("The %1 control is outside the phone screen. Move it inside the HUD area before saving.").arg(kind));
            return;
        }
    }
    QSet<QString> assignedKeys;
    assignedKeys.insert("Key_T");
    for (QGraphicsItem *graphicsItem : m_scene->items()) {
        auto *item = dynamic_cast<QGraphicsRectItem *>(graphicsItem);
        if (!item) continue;
        const QString kind = item->data(KindRole).toString();
        if (kind != "tap" && kind != "drag-start") continue;
        const QString key = qtKeyName(item->data(KeyRole).toString());
        if (assignedKeys.contains(key)) {
            QMessageBox::warning(this, tr("Duplicate key"), tr("The key %1 is assigned more than once. Change one of the controls before saving.").arg(key));
            return;
        }
        assignedKeys.insert(key);
    }
    QSet<int> startIds;
    QSet<int> endIds;
    for (QGraphicsItem *graphicsItem : m_scene->items()) {
        const QString kind = graphicsItem->data(KindRole).toString();
        if (kind == "drag-start") startIds.insert(graphicsItem->data(NodeIdRole).toInt());
        if (kind == "drag-end") endIds.insert(graphicsItem->data(NodeIdRole).toInt());
    }
    if (startIds != endIds) {
        QMessageBox::warning(this, tr("Incomplete drag mapping"),
                             tr("Every drag mapping needs both a START and END handle. Add the missing handle or delete the incomplete mapping."));
        return;
    }
    int emoteSteps = 0;
    int reloadSteps = 0;
    for (QGraphicsItem *graphicsItem : m_scene->items()) {
        const QString kind = graphicsItem->data(KindRole).toString();
        if (kind == "macro-emote") ++emoteSteps;
        if (kind == "macro-reload") ++reloadSteps;
    }
    if (emoteSteps != 1 || reloadSteps != 1) {
        QMessageBox::warning(this, tr("Hold combo setup"), tr("The hold combo needs exactly one EMOTE marker and one RELOAD marker. Remove duplicates or add the missing marker."));
        return;
    }
    m_script = QString::fromUtf8(QJsonDocument(buildScript()).toJson(QJsonDocument::Indented));
    accept();
}

QString KeyMapEditorDialog::generatedScript() const
{
    return m_script;
}
