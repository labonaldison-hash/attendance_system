#include <QApplication>
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QGroupBox>
#include <QComboBox>
#include <QFont>
#include <QFrame>
#include <QMessageBox>
#include <map>
#include <vector>
#include <string>
#include <sqlite3.h>

sqlite3* db = nullptr;
const char* dbPath = "attendance.db";

bool initDatabase() {
    int rc = sqlite3_open(dbPath, &db);
    if (rc != SQLITE_OK) {
        return false;
    }

    const char* createTableSQL = "CREATE TABLE IF NOT EXISTS attendance("
                                  "id TEXT PRIMARY KEY, "
                                  "name TEXT NOT NULL, "
                                  "status TEXT NOT NULL, "
                                  "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP);";

    char* errMsg = nullptr;
    rc = sqlite3_exec(db, createTableSQL, nullptr, nullptr, &errMsg);

    if (rc != SQLITE_OK) {
        sqlite3_free(errMsg);
        sqlite3_close(db);
        db = nullptr;
        return false;
    }

    return true;
}

bool insertAttendance(const std::string& id, const std::string& name, const std::string& status) {
    const char* insertSQL = "INSERT OR REPLACE INTO attendance (id, name, status) VALUES (?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(db, insertSQL, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, status.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return (rc == SQLITE_DONE);
}

std::string searchAttendance(const std::string& id) {
    const char* query = "SELECT name, status FROM attendance WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    std::string result = "";

    int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* name = (const char*)sqlite3_column_text(stmt, 0);
            const char* status = (const char*)sqlite3_column_text(stmt, 1);
            if (name && status) {
                result = std::string(name) + " | " + std::string(status);
            }
        }
    }

    sqlite3_finalize(stmt);
    return result;
}

std::vector<std::pair<std::string, std::pair<std::string, std::string>>> getAllRecords() {
    std::vector<std::pair<std::string, std::pair<std::string, std::string>>> records;

    const char* query = "SELECT id, name, status FROM attendance ORDER BY timestamp DESC;";
    sqlite3_stmt* stmt = nullptr;

    int rc = sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);
    if (rc == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* idPtr = (const char*)sqlite3_column_text(stmt, 0);
            const char* namePtr = (const char*)sqlite3_column_text(stmt, 1);
            const char* statusPtr = (const char*)sqlite3_column_text(stmt, 2);

            std::string id = idPtr ? idPtr : "";
            std::string name = namePtr ? namePtr : "";
            std::string status = statusPtr ? statusPtr : "";

            records.push_back({id, {name, status}});
        }
        sqlite3_finalize(stmt);
    }

    return records;
}

void closeDatabase() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
}

class AttendanceWindow : public QMainWindow {
    Q_OBJECT

public:
    AttendanceWindow(QWidget *parent = nullptr) : QMainWindow(parent) {
        setWindowTitle("Attendance Management System");
        setGeometry(100, 100, 700, 650);

        QWidget *centralWidget = new QWidget(this);
        setCentralWidget(centralWidget);

        QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

        QLabel *titleLabel = new QLabel("Attendance Management System");
        QFont titleFont("Arial", 16, QFont::Bold);
        titleLabel->setFont(titleFont);
        titleLabel->setAlignment(Qt::AlignCenter);
        mainLayout->addWidget(titleLabel);

        QFrame *line1 = new QFrame();
        line1->setFrameShape(QFrame::HLine);
        mainLayout->addWidget(line1);

        QGroupBox *markGroup = new QGroupBox("Mark Attendance");
        QVBoxLayout *markLayout = new QVBoxLayout();

        QHBoxLayout *idLayout = new QHBoxLayout();
        idLayout->addWidget(new QLabel("Student ID:"));
        inputStudentID = new QLineEdit();
        inputStudentID->setMaximumWidth(200);
        idLayout->addWidget(inputStudentID);
        idLayout->addStretch();
        markLayout->addLayout(idLayout);

        QHBoxLayout *nameLayout = new QHBoxLayout();
        nameLayout->addWidget(new QLabel("Student Name:"));
        inputStudentName = new QLineEdit();
        inputStudentName->setMaximumWidth(200);
        nameLayout->addWidget(inputStudentName);
        nameLayout->addStretch();
        markLayout->addLayout(nameLayout);

        QHBoxLayout *statusLayout = new QHBoxLayout();
        statusLayout->addWidget(new QLabel("Status:"));
        statusCombo = new QComboBox();
        statusCombo->addItem("Present");
        statusCombo->addItem("Absent");
        statusCombo->setMaximumWidth(200);
        statusLayout->addWidget(statusCombo);
        statusLayout->addStretch();
        markLayout->addLayout(statusLayout);

        QHBoxLayout *buttonLayout = new QHBoxLayout();
        QPushButton *btnMark = new QPushButton("Mark Attendance");
        QPushButton *btnClear = new QPushButton("Clear");

        buttonLayout->addWidget(btnMark);
        buttonLayout->addWidget(btnClear);
        buttonLayout->addStretch();
        markLayout->addLayout(buttonLayout);

        markGroup->setLayout(markLayout);
        mainLayout->addWidget(markGroup);

        QGroupBox *searchGroup = new QGroupBox("Search Attendance");
        QHBoxLayout *searchLayout = new QHBoxLayout();

        searchLayout->addWidget(new QLabel("Search by ID:"));
        inputSearchID = new QLineEdit();
        inputSearchID->setMaximumWidth(200);
        searchLayout->addWidget(inputSearchID);

        QPushButton *btnSearch = new QPushButton("Search");
        searchLayout->addWidget(btnSearch);
        searchLayout->addStretch();

        searchGroup->setLayout(searchLayout);
        mainLayout->addWidget(searchGroup);

        QFrame *line2 = new QFrame();
        line2->setFrameShape(QFrame::HLine);
        mainLayout->addWidget(line2);

        mainLayout->addWidget(new QLabel("Attendance Records:"));
        outputText = new QTextEdit();
        outputText->setReadOnly(true);
        mainLayout->addWidget(outputText);

        QPushButton *btnViewAll = new QPushButton("View All Records");
        mainLayout->addWidget(btnViewAll);

        connect(btnMark, &QPushButton::clicked, this, &AttendanceWindow::onMarkAttendance);
        connect(btnClear, &QPushButton::clicked, this, &AttendanceWindow::onClear);
        connect(btnSearch, &QPushButton::clicked, this, &AttendanceWindow::onSearch);
        connect(btnViewAll, &QPushButton::clicked, this, &AttendanceWindow::onViewAll);
    }

private slots:
    void onMarkAttendance() {
        QString studentID = inputStudentID->text().trimmed();
        QString studentName = inputStudentName->text().trimmed();
        QString status = statusCombo->currentText();

        if (studentID.isEmpty() || studentName.isEmpty()) {
            outputText->append("Error: Please enter Student ID and Name.");
            return;
        }

        std::string idStr = studentID.toStdString();
        std::string nameStr = studentName.toStdString();
        std::string statusStr = status.toStdString();

        if (insertAttendance(idStr, nameStr, statusStr)) {
            outputText->append(QString("Attendance marked for %1 (%2) - %3")
                              .arg(studentName, studentID, status));
            inputStudentID->clear();
            inputStudentName->clear();
            statusCombo->setCurrentIndex(0);
        } else {
            outputText->append("Error: Failed to save attendance record.");
        }
    }

    void onClear() {
        inputStudentID->clear();
        inputStudentName->clear();
        statusCombo->setCurrentIndex(0);
    }

    void onSearch() {
        QString searchID = inputSearchID->text().trimmed();
        if (searchID.isEmpty()) {
            outputText->append("Error: Please enter a Student ID to search.");
            return;
        }

        std::string idStr = searchID.toStdString();
        std::string result = searchAttendance(idStr);

        if (!result.empty()) {
            size_t pos = result.find(" | ");
            std::string name = result.substr(0, pos);
            std::string status = result.substr(pos + 3);

            outputText->append(QString("\n--- Search Result ---"));
            outputText->append(QString("Student ID: %1").arg(searchID));
            outputText->append(QString("Name: %1").arg(QString::fromStdString(name)));
            outputText->append(QString("Status: %1").arg(QString::fromStdString(status)));
            outputText->append(QString("-------------------\n"));
        } else {
            outputText->append(QString("No record found for Student ID: %1").arg(searchID));
        }
        inputSearchID->clear();
    }

    void onViewAll() {
        auto records = getAllRecords();

        if (records.empty()) {
            outputText->setText("No attendance records yet.");
            return;
        }

        outputText->clear();
        outputText->append("=========== ALL ATTENDANCE RECORDS ===========");
        outputText->append("");

        int count = 1;
        for (const auto& record : records) {
            outputText->append(QString("%1. ID: %2 | Name: %3 | Status: %4")
                              .arg(count)
                              .arg(QString::fromStdString(record.first))
                              .arg(QString::fromStdString(record.second.first))
                              .arg(QString::fromStdString(record.second.second)));
            count++;
        }
        outputText->append("");
        outputText->append("==============================================");
        outputText->append(QString("Total Records: %1").arg(records.size()));
    }

private:
    QLineEdit *inputStudentID;
    QLineEdit *inputStudentName;
    QComboBox *statusCombo;
    QLineEdit *inputSearchID;
    QTextEdit *outputText;
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    if (!initDatabase()) {
        QMessageBox::critical(nullptr, "Database Error", "Failed to initialize database!");
        return -1;
    }

    AttendanceWindow window;
    window.show();

    int result = app.exec();

    closeDatabase();

    return result;
}

#include "main.moc"
