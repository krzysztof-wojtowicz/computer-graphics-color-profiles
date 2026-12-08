#pragma once

#include <QGroupBox>

#include "color/ColorProfile.h"

class QComboBox;
class QDoubleSpinBox;

// Editor of one color profile: preset combo, gamma, white point (illuminant + xy) and R/G/B primaries.
class ProfileEditor : public QGroupBox {
    Q_OBJECT
public:
    explicit ProfileEditor(const QString& title, QWidget* parent = nullptr);

    // Values currently in the fields; name is the preset name or "Custom".
    color::ColorProfile profile() const;
    // Fills all fields, selects the matching preset / illuminant (or "Custom") and emits profileChanged once.
    void setProfile(const color::ColorProfile& profile);

signals:
    void profileChanged(const color::ColorProfile& profile);

private slots:
    void onPresetSelected(int index);
    void onIlluminantSelected(int index);
    void onFieldEdited();

private:
    struct XySpins {
        QDoubleSpinBox* x = nullptr;
        QDoubleSpinBox* y = nullptr;
    };
    XySpins addXyRow(const QString& label, const QString& prefix, int row);
    void setXy(const XySpins& s, const color::Chromaticity& c);
    static color::Chromaticity getXy(const XySpins& s);
    void syncCombos();

    QComboBox* m_preset = nullptr;
    QComboBox* m_illuminant = nullptr;
    QDoubleSpinBox* m_gamma = nullptr;
    XySpins m_white, m_red, m_green, m_blue;
    bool m_updating = false;
    class QGridLayout* m_grid = nullptr;
};
