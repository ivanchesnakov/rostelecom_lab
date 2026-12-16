#pragma once
#include <QHash>
#include <QMainWindow>

class QComboBox;
class QDoubleSpinBox;
class QGraphicsView;
class QLabel;
class QLineEdit;
class QSpinBox;
class QSqlTableModel;
class QTableView;
class GraphScene;
class ShapeItem;
struct ShapeRecord;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addShape();
    void linkSelected();
    void deleteSelected();
    void applyFilter();
    void resetFilter();
    void onTableSelectionChanged();
    void onShapeMoved(int id, const QPointF &pos);

private:
    void       buildUi();
    void       setupModel();
    void       loadScene();
    ShapeItem *createItem(const ShapeRecord &r);
    void       refreshModel();
    void       updateStatus();

    GraphScene     *m_scene = nullptr;
    QGraphicsView  *m_view = nullptr;
    QSqlTableModel *m_model = nullptr;
    QTableView     *m_table = nullptr;
    QHash<int, ShapeItem *> m_items;

    // создание
    QComboBox      *m_typeCombo = nullptr;
    QDoubleSpinBox *m_widthSpin = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QSpinBox       *m_sidesSpin = nullptr;
    // фильтр
    QLineEdit      *m_idFilter = nullptr;
    QComboBox      *m_typeFilter = nullptr;
    QSpinBox       *m_countMin = nullptr;
    QSpinBox       *m_countMax = nullptr;
    QLabel         *m_shownLabel = nullptr;
};
