#include "ui/ProfileEditor.h"

#include <cmath>

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QLabel>

#include "color/Presets.h"

namespace {

constexpr double kXyTol = 5.1e-6;  // spin boxes have 5 decimals (lecture illuminant table)
constexpr double kGammaTol = 5.1e-4;

bool sameXy(const color::Chromaticity& a, const color::Chromaticity& b) {
    return std::abs(a.x - b.x) < kXyTol && std::abs(a.y - b.y) < kXyTol;
}

QDoubleSpinBox* makeXySpin(const QString& name) {
    auto* s = new QDoubleSpinBox;
    s->setObjectName(name);
    s->setDecimals(5);
    s->setRange(0.0001, 1.0);
    s->setSingleStep(0.001);
    return s;
}

}  // namespace

ProfileEditor::ProfileEditor(const QString& title, QWidget* parent) : QGroupBox(title, parent) {
    m_grid = new QGridLayout(this);

    m_preset = new QComboBox;
    m_preset->setObjectName("presetCombo");
    for (const auto& p : color::presetProfiles())
        m_preset->addItem(QString::fromStdString(p.name));
    m_preset->addItem(tr("Custom"));
    m_grid->addWidget(new QLabel(tr("Profile")), 0, 0);
    m_grid->addWidget(m_preset, 0, 1, 1, 4);

    m_gamma = new QDoubleSpinBox;
    m_gamma->setObjectName("gammaSpin");
    m_gamma->setDecimals(3);
    m_gamma->setRange(0.1, 10.0);
    m_gamma->setSingleStep(0.1);
    m_grid->addWidget(new QLabel(tr("Gamma")), 1, 0);
    m_grid->addWidget(m_gamma, 1, 1, 1, 4);

    m_illuminant = new QComboBox;
    m_illuminant->setObjectName("illuminantCombo");
    for (const auto& i : color::illuminants())
        m_illuminant->addItem(QString::fromStdString(i.name));
    m_illuminant->addItem(tr("Custom"));
    m_grid->addWidget(new QLabel(tr("White")), 2, 0);
    m_grid->addWidget(m_illuminant, 2, 1);
    m_white = addXyRow(QString(), "white", 2);
    m_red = addXyRow(tr("Red"), "red", 3);
    m_green = addXyRow(tr("Green"), "green", 4);
    m_blue = addXyRow(tr("Blue"), "blue", 5);

    connect(m_preset, qOverload<int>(&QComboBox::currentIndexChanged), this, &ProfileEditor::onPresetSelected);
    connect(m_illuminant, qOverload<int>(&QComboBox::currentIndexChanged), this,
            &ProfileEditor::onIlluminantSelected);
    for (QDoubleSpinBox* s : {m_gamma, m_white.x, m_white.y, m_red.x, m_red.y, m_green.x, m_green.y, m_blue.x,
                              m_blue.y})
        connect(s, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double) { onFieldEdited(); });

    setProfile(color::presetProfiles().front());
}

ProfileEditor::XySpins ProfileEditor::addXyRow(const QString& label, const QString& prefix, int row) {
    XySpins s{makeXySpin(prefix + "X"), makeXySpin(prefix + "Y")};
    int col = 1;
    if (!label.isEmpty()) {
        m_grid->addWidget(new QLabel(label), row, 0);
    } else {
        col = 2;  // white: illuminant combo occupies column 1
    }
    m_grid->addWidget(new QLabel("x"), row, col, Qt::AlignRight);
    m_grid->addWidget(s.x, row, col + 1);
    m_grid->addWidget(new QLabel("y"), row, col + 2, Qt::AlignRight);
    m_grid->addWidget(s.y, row, col + 3);
    return s;
}

void ProfileEditor::setXy(const XySpins& s, const color::Chromaticity& c) {
    s.x->setValue(c.x);
    s.y->setValue(c.y);
}

color::Chromaticity ProfileEditor::getXy(const XySpins& s) {
    return {s.x->value(), s.y->value()};
}

color::ColorProfile ProfileEditor::profile() const {
    color::ColorProfile p;
    p.name = m_preset->currentText().toStdString();
    p.gamma = m_gamma->value();
    p.white = getXy(m_white);
    p.red = getXy(m_red);
    p.green = getXy(m_green);
    p.blue = getXy(m_blue);
    return p;
}

void ProfileEditor::setProfile(const color::ColorProfile& p) {
    m_updating = true;
    m_gamma->setValue(p.gamma);
    setXy(m_white, p.white);
    setXy(m_red, p.red);
    setXy(m_green, p.green);
    setXy(m_blue, p.blue);
    syncCombos();
    m_updating = false;
    emit profileChanged(profile());
}

// Selects the preset / illuminant matching the current field values, "Custom" otherwise.
void ProfileEditor::syncCombos() {
    const color::ColorProfile cur = profile();
    int preset = m_preset->count() - 1;
    const auto& presets = color::presetProfiles();
    for (std::size_t i = 0; i < presets.size(); ++i) {
        const auto& q = presets[i];
        if (std::abs(q.gamma - cur.gamma) < kGammaTol && sameXy(q.white, cur.white) && sameXy(q.red, cur.red) &&
            sameXy(q.green, cur.green) && sameXy(q.blue, cur.blue)) {
            preset = static_cast<int>(i);
            break;
        }
    }
    int illum = m_illuminant->count() - 1;
    const auto& ills = color::illuminants();
    for (std::size_t i = 0; i < ills.size(); ++i) {
        if (sameXy(ills[i].xy, cur.white)) {
            illum = static_cast<int>(i);
            break;
        }
    }
    const bool prev = m_updating;
    m_updating = true;
    m_preset->setCurrentIndex(preset);
    m_illuminant->setCurrentIndex(illum);
    m_updating = prev;
}

void ProfileEditor::onPresetSelected(int index) {
    if (m_updating) return;
    const auto& presets = color::presetProfiles();
    if (index < 0 || static_cast<std::size_t>(index) >= presets.size()) return;  // "Custom": keep fields
    setProfile(presets[static_cast<std::size_t>(index)]);
}

void ProfileEditor::onIlluminantSelected(int index) {
    if (m_updating) return;
    const auto& ills = color::illuminants();
    if (index < 0 || static_cast<std::size_t>(index) >= ills.size()) return;
    m_updating = true;
    setXy(m_white, ills[static_cast<std::size_t>(index)].xy);
    m_updating = false;
    onFieldEdited();
}

void ProfileEditor::onFieldEdited() {
    if (m_updating) return;
    // A manual edit leaves the preset; the illuminant stays only if the white xy still matches one.
    m_updating = true;
    m_preset->setCurrentIndex(m_preset->count() - 1);
    const color::Chromaticity w = getXy(m_white);
    int illum = m_illuminant->count() - 1;
    const auto& ills = color::illuminants();
    for (std::size_t i = 0; i < ills.size(); ++i)
        if (sameXy(ills[i].xy, w)) {
            illum = static_cast<int>(i);
            break;
        }
    m_illuminant->setCurrentIndex(illum);
    m_updating = false;
    emit profileChanged(profile());
}
