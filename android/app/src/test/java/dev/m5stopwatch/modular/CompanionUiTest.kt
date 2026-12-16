package dev.m5stopwatch.modular

import androidx.compose.ui.test.*
import androidx.compose.ui.test.junit4.createComposeRule
import androidx.test.core.app.ApplicationProvider
import dev.m5stopwatch.modular.data.DeviceRepository
import dev.m5stopwatch.modular.ui.CompanionApp
import org.junit.Rule
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.RobolectricTestRunner
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
@Config(sdk=[28,35],qualifiers="en-rUS-w320dp-h640dp")
class CompanionUiTest {
    @get:Rule val compose=createComposeRule()
    @Test fun allManagementFormsRemainReachableOnSmallScreens() {
        val repo=DeviceRepository(ApplicationProvider.getApplicationContext())
        repo.alarms.value=org.json.JSONArray().put(org.json.JSONObject().put("hour",8).put("minute",30).put("days",127).put("enabled",true))
        compose.setContent { CompanionApp(repo) {} }
        compose.onNodeWithText("Find StopWatch").assertIsDisplayed()
        compose.onNodeWithText("Pages").performClick()
        compose.onNodeWithText("Save page layout").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Badge").performClick()
        compose.onNodeWithText("Portfolio URL").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Tools").performClick()
        compose.onAllNodesWithText("S").onLast().performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Save alarms").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Media").performScrollTo().performClick()
        compose.onNodeWithText("Enable media info access").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Open Media on M5").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Notes").performScrollTo().performClick()
        compose.onNodeWithText("Import model ZIP").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Home").performScrollTo().performClick()
        compose.onNodeWithText("Home Assistant").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("USB").performScrollTo().performClick()
        compose.onNodeWithText("Send text").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("GPIO").performScrollTo().performClick()
        compose.onNodeWithText("Safe Off All").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Scan I2C bus").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Apply NeoPixel").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Send UART").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Settings").performClick()
        compose.onNodeWithText("Home menu & status bar").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Bridge token").performScrollTo().assertIsDisplayed()
        compose.onNodeWithText("Export preferences").performScrollTo().assertIsDisplayed()
    }
}
