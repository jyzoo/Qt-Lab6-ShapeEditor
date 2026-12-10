#include <QApplication>
#include <QColorDialog>
#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

struct Shape {
    enum Kind { Line, Rectangle, Ellipse } kind;
    QPoint start, end;
    QColor color;
    int width = 2;
};

class DrawingCanvas final : public QWidget {
    Q_OBJECT
public:
    explicit DrawingCanvas(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumSize(500, 360);
        setAutoFillBackground(true);
        setPalette(QPalette(Qt::white));
    }
    void setKind(Shape::Kind kind) { kind_ = kind; }
    void setColor(const QColor &color) { color_ = color; }
    void setPenWidth(int width) { width_ = width; }
    void setAntialiasing(bool enabled) { antialiasing_ = enabled; update(); }
    int shapeCount() const { return shapes_.size(); }
    void clear() { shapes_.clear(); update(); emit countChanged(0); }
signals:
    void countChanged(int count);
protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, antialiasing_);
        for (const Shape &shape : shapes_) drawShape(painter, shape);
        if (drawing_) drawShape(painter, preview_);
    }
    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() != Qt::LeftButton) return;
        drawing_ = true;
        preview_ = {kind_, event->position().toPoint(), event->position().toPoint(), color_, width_};
        update();
    }
    void mouseMoveEvent(QMouseEvent *event) override {
        if (!drawing_) return;
        preview_.end = event->position().toPoint();
        update();
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if (!drawing_ || event->button() != Qt::LeftButton) return;
        preview_.end = event->position().toPoint();
        shapes_.append(preview_);
        drawing_ = false;
        update();
        emit countChanged(shapes_.size());
    }
private:
    static void drawShape(QPainter &painter, const Shape &shape) {
        painter.save();
        painter.setPen(QPen(shape.color, shape.width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QColor fill = shape.color; fill.setAlpha(65);
        painter.setBrush(shape.kind == Shape::Line ? Qt::NoBrush : QBrush(fill));
        const QRect rect(shape.start, shape.end);
        switch (shape.kind) {
        case Shape::Line: painter.drawLine(shape.start, shape.end); break;
        case Shape::Rectangle: painter.drawRect(rect.normalized()); break;
        case Shape::Ellipse: painter.drawEllipse(rect.normalized()); break;
        }
        painter.restore();
    }
    QList<Shape> shapes_;
    Shape preview_{Shape::Line, {}, {}, Qt::black, 2};
    Shape::Kind kind_ = Shape::Line;
    QColor color_ = Qt::black;
    int width_ = 2;
    bool drawing_ = false, antialiasing_ = true;
};

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        auto *root = new QWidget;
        auto *layout = new QVBoxLayout(root);
        auto *tools = new QHBoxLayout;
        auto *kind = new QComboBox;
        kind->addItems({tr("Линия"), tr("Прямоугольник"), tr("Эллипс")});
        auto *colorButton = new QPushButton(tr("Цвет контура…"));
        auto *width = new QSpinBox; width->setRange(1, 20); width->setValue(2);
        auto *smooth = new QCheckBox(tr("Сглаживание")); smooth->setChecked(true);
        auto *clear = new QPushButton(tr("Очистить"));
        count_ = new QLabel(tr("Фигур: 0"));
        tools->addWidget(kind); tools->addWidget(colorButton); tools->addWidget(new QLabel(tr("Толщина:")));
        tools->addWidget(width); tools->addWidget(smooth); tools->addWidget(clear); tools->addWidget(count_);
        canvas_ = new DrawingCanvas;
        layout->addLayout(tools); layout->addWidget(canvas_);
        setCentralWidget(root); setWindowTitle(tr("ShapeEditor — пользовательское рисование")); resize(850, 560);
        connect(kind, &QComboBox::currentIndexChanged, this, [this](int i) { canvas_->setKind(static_cast<Shape::Kind>(i)); });
        connect(width, &QSpinBox::valueChanged, canvas_, &DrawingCanvas::setPenWidth);
        connect(smooth, &QCheckBox::toggled, canvas_, &DrawingCanvas::setAntialiasing);
        connect(clear, &QPushButton::clicked, canvas_, &DrawingCanvas::clear);
        connect(canvas_, &DrawingCanvas::countChanged, this, [this](int n) { count_->setText(tr("Фигур: %1").arg(n)); });
        connect(colorButton, &QPushButton::clicked, this, [this] {
            const QColor color = QColorDialog::getColor(Qt::black, this, tr("Цвет контура"));
            if (color.isValid()) canvas_->setColor(color);
        });
    }
private:
    DrawingCanvas *canvas_;
    QLabel *count_;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow window; window.show();
    return app.exec();
}

#include "main.moc"
