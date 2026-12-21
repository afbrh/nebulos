package com.noryan.nebulos.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp
import nebulos.shared.generated.resources.Res
import nebulos.shared.generated.resources.hylian_pixel
import org.jetbrains.compose.resources.Font

// Same palette and pixel font as RomRunner: true-black OLED background, brand orange highlight.
val Slate90 = Color(0xFF000000)
val Amber80 = Color(0xFFFFD9A6)
val BrandOrange = Color(0xFFFF6B4A)
val BrandNavy = Color(0xFF0E0A22)
val HighlightColor = BrandOrange
/** Games that run on a native port / recompilation core instead of an emulation core (home screen list). */
val NativePortColor = Color(0xFF22D3EE)

/** Chunky 5x7 pixel face in the spirit of the SNES Zelda dialogue text (drawn from scratch by tools/make_hylian_font.py); the whole app uses it. */
@Composable fun hylianPixel(): FontFamily = FontFamily(Font(Res.font.hylian_pixel))

private fun ts(size: Int, f: FontFamily) = TextStyle(fontFamily = f, fontWeight = FontWeight.Normal, fontSize = size.sp)

fun nebulosTypography(f: FontFamily) = Typography(
    displayLarge = ts(40, f), displayMedium = ts(34, f), displaySmall = ts(30, f),
    headlineLarge = ts(28, f), headlineMedium = ts(24, f), headlineSmall = ts(20, f),
    titleLarge = ts(26, f), titleMedium = ts(17, f), titleSmall = ts(15, f),
    bodyLarge = ts(16, f), bodyMedium = ts(15, f), bodySmall = ts(13, f),
    labelLarge = ts(15, f), labelMedium = ts(13, f), labelSmall = ts(12, f)
)

@Composable
fun NebulosTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = darkColorScheme(primary = HighlightColor, onPrimary = BrandNavy, secondary = Amber80, onBackground = Color(0xFFF4F5FA), onSurface = Color(0xFFF4F5FA), onSurfaceVariant = Color(0xFFB8B8C4), background = Slate90, surface = Slate90),
        typography = nebulosTypography(hylianPixel()), content = content
    )
}
