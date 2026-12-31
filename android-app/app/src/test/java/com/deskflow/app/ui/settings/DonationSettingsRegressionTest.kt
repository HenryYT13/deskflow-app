package com.deskflow.app.ui.settings

import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/**
 * Regression test guarding that the optional Donate / Support DeskFlow section
 * remains present, localized, and optional in Android Settings.
 */
class DonationSettingsRegressionTest {

    private fun resolveProjectFile(relativeFromAppDir: String): File {
        val candidates = listOf(
            File(relativeFromAppDir),
            File("app/$relativeFromAppDir"),
            File("android-app/app/$relativeFromAppDir")
        )
        return candidates.firstOrNull { it.exists() }
            ?: error("Could not locate $relativeFromAppDir from ${File(".").absolutePath}")
    }

    @Test
    fun settingsScreen_containsOptionalSupportDeskFlowCardAndAction() {
        val settingsSrc = resolveProjectFile("src/main/java/com/deskflow/app/ui/settings/SettingsScreen.kt").readText()
        assertTrue(settingsSrc.contains("R.string.donation_title"))
        assertTrue(settingsSrc.contains("R.string.donation_settings_desc"))
        assertTrue(settingsSrc.contains("R.string.donation_settings_action"))
        assertTrue(settingsSrc.contains("onDonate"))
    }

    @Test
    fun donationStrings_existInEnglishAndVietnameseAndHighlightOptionalSupport() {
        val enXml = resolveProjectFile("src/main/res/values/strings.xml").readText()
        val viXml = resolveProjectFile("src/main/res/values-vi/strings.xml").readText()

        assertTrue(enXml.contains("name=\"donation_title\">Support DeskFlow"))
        assertTrue(enXml.contains("name=\"donation_settings_desc\""))
        assertTrue(enXml.contains("Completely optional"))
        assertTrue(viXml.contains("name=\"donation_title\">Ủng hộ DeskFlow"))
        assertTrue(viXml.contains("name=\"donation_settings_desc\""))
        assertTrue(viXml.contains("Hoàn toàn tự nguyện"))
    }
}
