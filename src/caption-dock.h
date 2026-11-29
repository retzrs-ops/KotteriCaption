#pragma once
#include <QComboBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStringList>
#include <QTimer>
#include <QWidget>
#include <vector>

class CaptionDock : public QWidget {
	Q_OBJECT
public:
	explicit CaptionDock(QWidget *parent = nullptr);

private slots:
	void refresh();
	void onAddCaption();

private:
	struct Row {
		QWidget *box = nullptr;
		QLabel *name = nullptr;
		QPlainTextEdit *edit = nullptr;
		QPushButton *visible = nullptr;
		QPushButton *settings = nullptr;
		QLabel *note = nullptr;
		QComboBox *pop = nullptr;   // 止め / 別々 / 同期
		QComboBox *style = nullptr; // まとめて / 波
		QTimer *debounce = nullptr;
		QString source; // この行が受け持つソース名
	};
	void applyText(int i);
	void toggleVisible(int i);
	void openSettings(int i);
	void applyPop(int i);

	QPushButton *btnAdd_;
	QLabel *empty_;
	std::vector<Row> rows_;
	int total_ = 0;
};

void kcap_add_dock();
