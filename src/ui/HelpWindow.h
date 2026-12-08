#pragma once

#include <QDialog>
#include <QString>

class QComboBox;
class QTextBrowser;

enum class HelpLanguage { English, Polish };

// Non-modal window with the documentation (Markdown from the resources) and an EN / PL switch.
class HelpWindow : public QDialog {
    Q_OBJECT
public:
    explicit HelpWindow(QWidget* parent = nullptr);

    HelpLanguage language() const { return m_language; }
    void setLanguage(HelpLanguage language);

    // Resource path of the help file in the given language.
    static QString helpPath(HelpLanguage language);

private:
    HelpLanguage m_language = HelpLanguage::English;
    QTextBrowser* m_browser = nullptr;
    QComboBox* m_languageBox = nullptr;
};
