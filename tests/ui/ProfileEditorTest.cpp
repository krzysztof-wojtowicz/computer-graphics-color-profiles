#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSignalSpy>

#include <gtest/gtest.h>

#include "color/Presets.h"
#include "ui/ProfileEditor.h"

Q_DECLARE_METATYPE(color::ColorProfile)

namespace {
QComboBox* preset(ProfileEditor& e) { return e.findChild<QComboBox*>("presetCombo"); }
QComboBox* illum(ProfileEditor& e) { return e.findChild<QComboBox*>("illuminantCombo"); }
QDoubleSpinBox* spin(ProfileEditor& e, const char* n) { return e.findChild<QDoubleSpinBox*>(n); }
}  // namespace

TEST(ProfileEditorTest, SelectingPresetFillsFields) {
    qRegisterMetaType<color::ColorProfile>();
    ProfileEditor e("Test");
    QSignalSpy spy(&e, &ProfileEditor::profileChanged);
    preset(e)->setCurrentText("Wide Gamut");
    ASSERT_EQ(spy.count(), 1);
    const auto wg = *color::findPreset("Wide Gamut");
    EXPECT_NEAR(spin(e, "gammaSpin")->value(), wg.gamma, 1e-9);
    EXPECT_NEAR(spin(e, "greenY")->value(), wg.green.y, 1e-9);
    EXPECT_NEAR(spin(e, "whiteX")->value(), wg.white.x, 1e-9);
    EXPECT_EQ(preset(e)->currentText(), "Wide Gamut");
    EXPECT_EQ(illum(e)->currentText(), "D50");
    EXPECT_EQ(e.profile().name, "Wide Gamut");
}

TEST(ProfileEditorTest, EditingFieldSwitchesToCustomAndEmits) {
    qRegisterMetaType<color::ColorProfile>();
    ProfileEditor e("Test");
    preset(e)->setCurrentText("sRGB");
    QSignalSpy spy(&e, &ProfileEditor::profileChanged);
    spin(e, "redX")->setValue(0.7);
    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(preset(e)->currentText(), "Custom");
    EXPECT_EQ(illum(e)->currentText(), "D65");  // white unchanged
    const auto p = spy.at(0).at(0).value<color::ColorProfile>();
    EXPECT_NEAR(p.red.x, 0.7, 1e-9);
    EXPECT_EQ(p.name, "Custom");
}

TEST(ProfileEditorTest, EditingWhiteSwitchesIlluminantToCustom) {
    ProfileEditor e("Test");
    spin(e, "whiteX")->setValue(0.4);
    EXPECT_EQ(illum(e)->currentText(), "Custom");
    EXPECT_EQ(preset(e)->currentText(), "Custom");
}

TEST(ProfileEditorTest, SelectingIlluminantSetsWhiteAndEmitsOnce) {
    qRegisterMetaType<color::ColorProfile>();
    ProfileEditor e("Test");
    QSignalSpy spy(&e, &ProfileEditor::profileChanged);
    illum(e)->setCurrentText("D50");
    EXPECT_EQ(spy.count(), 1);
    EXPECT_NEAR(spin(e, "whiteX")->value(), 0.34567, 1e-9);
    EXPECT_EQ(illum(e)->currentText(), "D50");
}

TEST(ProfileEditorTest, SetProfileRoundTripsAllPresets) {
    ProfileEditor e("Test");
    for (const auto& p : color::presetProfiles()) {
        e.setProfile(p);
        EXPECT_EQ(e.profile().name, p.name);
        EXPECT_NEAR(e.profile().gamma, p.gamma, 1e-3);
    }
}
