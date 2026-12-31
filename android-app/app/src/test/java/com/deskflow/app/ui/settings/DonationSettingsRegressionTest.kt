package com.deskflow.app.ui.settings

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File

/**
 * Regression test guarding that the optional Donate / Support DeskFlow section
 * remains present, localized, backend-driven, and optional in Android Settings.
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
    fun settingsScreen_containsOptionalSupportDeskFlowCardAndLiveStates() {
        val settingsSrc = resolveProjectFile("src/main/java/com/deskflow/app/ui/settings/SettingsScreen.kt").readText()
        val donationSrc = resolveProjectFile("src/main/java/com/deskflow/app/ui/donation/DonationScreen.kt").readText()
        val unifiedSrc = resolveProjectFile("src/main/java/com/deskflow/app/ui/DeskFlowUnifiedScreen.kt").readText()
        val pairingSrc = resolveProjectFile("src/main/java/com/deskflow/app/ui/pairing/PairingScreen.kt").readText()

        assertTrue(settingsSrc.contains("R.string.donation_title"))
        assertTrue(settingsSrc.contains("R.string.donation_settings_desc"))
        assertTrue(settingsSrc.contains("R.string.donation_settings_action"))
        assertTrue(settingsSrc.contains("getDonationStatistics"))
        assertTrue(settingsSrc.contains("supportLoading"))
        assertTrue(settingsSrc.contains("supportError"))
        assertTrue(settingsSrc.contains("onDonate"))

        assertTrue(donationSrc.contains("qrLoadFailed"))
        assertTrue(donationSrc.contains("summaryLoading"))
        assertTrue(donationSrc.contains("summaryError"))
        assertTrue(donationSrc.contains("R.string.donation_unconfigured"))
        assertTrue(unifiedSrc.contains("donationReturnRoute"))
        assertTrue(pairingSrc.contains("DonationScreen"))

        assertFalse(settingsSrc.contains("102888932897"))
        assertFalse(donationSrc.contains("102888932897"))
        assertFalse(donationSrc.contains("SEVQR"))
    }

    @Test
    fun donationStrings_existInEnglishAndVietnameseAndHighlightOptionalSupport() {
        val enXml = resolveProjectFile("src/main/res/values/strings.xml").readText()
        val viXml = resolveProjectFile("src/main/res/values-vi/strings.xml").readText()

        assertTrue(enXml.contains("name=\"donation_title\">Support DeskFlow"))
        assertTrue(enXml.contains("name=\"donation_settings_desc\""))
        assertTrue(enXml.contains("Completely optional"))
        assertTrue(enXml.contains("name=\"donation_unconfigured\""))
        assertTrue(viXml.contains("name=\"donation_title\">Ủng hộ DeskFlow"))
        assertTrue(viXml.contains("name=\"donation_settings_desc\""))
        assertTrue(viXml.contains("Hoàn toàn tự nguyện"))
        assertTrue(viXml.contains("name=\"donation_unconfigured\""))
    }
}
