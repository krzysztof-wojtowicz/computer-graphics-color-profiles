#include "ui/HelpWindow.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QTextBrowser>
#include <QVBoxLayout>

HelpWindow::HelpWindow(QWidget* parent) : QDialog(parent) {
    setObjectName("helpWindow");
    setModal(false);
    setWindowTitle(tr("Help"));
    resize(720, 800);

    m_browser = new QTextBrowser;
    m_browser->setObjectName("helpBrowser");
    m_browser->setOpenExternalLinks(true);

    m_languageBox = new QComboBox;
    m_languageBox->setObjectName("helpLanguageBox");
    m_languageBox->addItem("English", static_cast<int>(HelpLanguage::English));
    m_languageBox->addItem("Polski", static_cast<int>(HelpLanguage::Polish));
    connect(m_languageBox, &QComboBox::currentIndexChanged, this, [this](int index) {
        setLanguage(static_cast<HelpLanguage>(m_languageBox->itemData(index).toInt()));
    });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);

    auto* bottom = new QHBoxLayout;
    bottom->addWidget(new QLabel(tr("Language:")));
    bottom->addWidget(m_languageBox);
    bottom->addStretch();
    bottom->addWidget(buttons);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(m_browser);
    layout->addLayout(bottom);

    setLanguage(HelpLanguage::English);
}

QString HelpWindow::helpPath(HelpLanguage language) {
    return language == HelpLanguage::Polish ? QStringLiteral(":/help/help_pl.md")
                                            : QStringLiteral(":/help/help_en.md");
}

void HelpWindow::setLanguage(HelpLanguage language) {
    m_language = language;
    {
        const QSignalBlocker blocker(m_languageBox);
        m_languageBox->setCurrentIndex(language == HelpLanguage::Polish ? 1 : 0);
    }
    QFile file(helpPath(language));
    if (!file.open(QIODevice::ReadOnly)) {
        m_browser->setPlainText(tr("Cannot open %1: %2").arg(file.fileName(), file.errorString()));
        return;
    }
    m_browser->setMarkdown(QString::fromUtf8(file.readAll()));
}
