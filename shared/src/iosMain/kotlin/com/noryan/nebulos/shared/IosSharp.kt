package com.noryan.nebulos.shared

import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asSkiaBitmap
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.drawIntoCanvas
import androidx.compose.ui.graphics.nativeCanvas
import org.jetbrains.skia.FilterMipmap
import org.jetbrains.skia.FilterMode
import org.jetbrains.skia.FilterTileMode
import org.jetbrains.skia.Image
import org.jetbrains.skia.MipmapMode
import org.jetbrains.skia.Paint
import org.jetbrains.skia.Rect
import org.jetbrains.skia.RuntimeEffect
import org.jetbrains.skia.RuntimeShaderBuilder

// "Sharp bilinear", for a picture that is not a whole multiple of the game's pixels: the same as enlarging it by the whole number
// below the scale with hard edges and smoothing only the rest, so each game pixel stays flat and only its rim is blended.
private val sharp = RuntimeEffect.makeForShader("""
    uniform shader image;
    uniform float2 origin;
    uniform float2 scale;
    half4 main(float2 p) {
        float2 t = (p - origin) / scale;
        float2 i = floor(t);
        float2 pre = max(floor(scale), float2(1.0));
        float2 region = float2(0.5) - float2(0.5) / pre;
        float2 d = t - i - float2(0.5);
        return image.eval(i + (d - clamp(d, -region, region)) * pre + float2(0.5));
    }
""")

internal fun DrawScope.drawSharp(img: ImageBitmap, x: Int, y: Int, w: Int, h: Int) {
    val source = Image.makeFromBitmap(img.asSkiaBitmap())
    val pixels = source.makeShader(FilterTileMode.CLAMP, FilterTileMode.CLAMP, FilterMipmap(FilterMode.LINEAR, MipmapMode.NONE), null)
    val builder = RuntimeShaderBuilder(sharp)
    builder.child("image", pixels)
    builder.uniform("origin", x.toFloat(), y.toFloat())
    builder.uniform("scale", w.toFloat() / img.width, h.toFloat() / img.height)
    val shader = builder.makeShader()
    val paint = Paint().apply { this.shader = shader }
    drawIntoCanvas { it.nativeCanvas.drawRect(Rect.makeXYWH(x.toFloat(), y.toFloat(), w.toFloat(), h.toFloat()), paint) }
    paint.close(); shader.close(); builder.close(); pixels.close(); source.close()
}
