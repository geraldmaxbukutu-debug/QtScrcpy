#ifndef KEYMAPEDITORDIALOG_H
#define KEYMAPEDITORDIALOG_H

#include <QDialog>
#include <QJsonObject>
#include <QJsonArray>
#include <QPointF>

class QGraphicsScene;
class QGraphicsView;
class QGraphicsRectItem;
class QDoubleSpinBox;

class KeyMapEditorDialog : public QDialog
{
    Q_OBJECT
public:
    explicit KeyMapEditorDialog(QWidget *parent = nullptr);
    QString generatedScript() const;
    bool loadScript(const QString &script);

private slots:
    void addTap();
    void addDrag();
    void addJoystick();
    void addHoldCombo();
    void loadBackground();
    void assignSelectedKey();
    void deleteSelected();
    void importMapping();
    void saveAndClose();

private:
    QGraphicsRectItem *addNode(const QString &kind, const QString &key, const QPointF &normalizedPos);
    QJsonObject buildScript() const;

    QGraphicsScene *m_scene = nullptr;
    QGraphicsView *m_view = nullptr;
    QDoubleSpinBox *m_aimSpeedX = nullptr;
    QDoubleSpinBox *m_aimSpeedY = nullptr;
    QString m_script;
    QString m_switchKey = "Key_QuoteLeft";
    QJsonArray m_passthroughNodes;
};

#endif
