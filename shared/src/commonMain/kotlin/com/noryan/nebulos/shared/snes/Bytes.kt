package com.noryan.nebulos.shared.snes

/** Growable byte output (stands in for java.io.ByteArrayOutputStream, which common code does not have). */
class ByteOut(initial: Int = 64) {
    private var buf = ByteArray(initial.coerceAtLeast(16))
    private var n = 0
    fun size() = n
    private fun room(extra: Int) {
        if (n + extra > buf.size) buf = buf.copyOf(maxOf(buf.size * 2, n + extra))
    }
    fun write(b: Int) { room(1); buf[n++] = b.toByte() }
    fun write(a: ByteArray) { room(a.size); a.copyInto(buf, n); n += a.size }
    fun toByteArray(): ByteArray = buf.copyOf(n)
}

/** Smallest-first queue of ints (duplicates kept), like java.util.PriorityQueue<Int>. */
class IntMinQueue {
    private var a = IntArray(32)
    private var n = 0
    fun add(v: Int) {
        if (n == a.size) a = a.copyOf(n * 2)
        var i = n++
        while (i > 0) {
            val p = (i - 1) / 2
            if (a[p] <= v) break
            a[i] = a[p]; i = p
        }
        a[i] = v
    }
    fun peek(): Int? = if (n == 0) null else a[0]
    fun poll(): Int? {
        if (n == 0) return null
        val top = a[0]
        val last = a[--n]
        var i = 0
        while (true) {
            var c = 2 * i + 1
            if (c >= n) break
            if (c + 1 < n && a[c + 1] < a[c]) c++
            if (a[c] >= last) break
            a[i] = a[c]; i = c
        }
        if (n > 0) a[i] = last
        return top
    }
}

private fun rotl(x: Int, s: Int) = (x shl s) or (x ushr (32 - s))
private fun rotr(x: Int, s: Int) = (x ushr s) or (x shl (32 - s))

private fun pad(data: ByteArray): ByteArray {
    val total = ((data.size + 8) / 64 + 1) * 64
    val m = ByteArray(total)
    data.copyInto(m)
    m[data.size] = 0x80.toByte()
    val bits = data.size.toLong() * 8
    for (i in 0 until 8) m[total - 1 - i] = (bits ushr (8 * i)).toByte()
    return m
}

private fun word(m: ByteArray, o: Int) =
    ((m[o].toInt() and 255) shl 24) or ((m[o + 1].toInt() and 255) shl 16) or ((m[o + 2].toInt() and 255) shl 8) or (m[o + 3].toInt() and 255)

private fun bytes(h: IntArray): ByteArray = ByteArray(h.size * 4) { (h[it / 4] ushr (24 - 8 * (it % 4))).toByte() }

fun sha1(data: ByteArray): ByteArray {
    val h = intArrayOf(0x67452301, 0xEFCDAB89.toInt(), 0x98BADCFE.toInt(), 0x10325476, 0xC3D2E1F0.toInt())
    val m = pad(data)
    val w = IntArray(80)
    for (blk in 0 until m.size / 64) {
        for (i in 0 until 16) w[i] = word(m, blk * 64 + i * 4)
        for (i in 16 until 80) w[i] = rotl(w[i - 3] xor w[i - 8] xor w[i - 14] xor w[i - 16], 1)
        var a = h[0]; var b = h[1]; var c = h[2]; var d = h[3]; var e = h[4]
        for (i in 0 until 80) {
            val f: Int; val k: Int
            when {
                i < 20 -> { f = (b and c) or (b.inv() and d); k = 0x5A827999 }
                i < 40 -> { f = b xor c xor d; k = 0x6ED9EBA1 }
                i < 60 -> { f = (b and c) or (b and d) or (c and d); k = 0x8F1BBCDC.toInt() }
                else -> { f = b xor c xor d; k = 0xCA62C1D6.toInt() }
            }
            val t = rotl(a, 5) + f + e + k + w[i]
            e = d; d = c; c = rotl(b, 30); b = a; a = t
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e
    }
    return bytes(h)
}

private val K256 = intArrayOf(
    0x428a2f98, 0x71374491, 0xb5c0fbcf.toInt(), 0xe9b5dba5.toInt(), 0x3956c25b, 0x59f111f1, 0x923f82a4.toInt(), 0xab1c5ed5.toInt(),
    0xd807aa98.toInt(), 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe.toInt(), 0x9bdc06a7.toInt(), 0xc19bf174.toInt(),
    0xe49b69c1.toInt(), 0xefbe4786.toInt(), 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152.toInt(), 0xa831c66d.toInt(), 0xb00327c8.toInt(), 0xbf597fc7.toInt(), 0xc6e00bf3.toInt(), 0xd5a79147.toInt(), 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e.toInt(), 0x92722c85.toInt(),
    0xa2bfe8a1.toInt(), 0xa81a664b.toInt(), 0xc24b8b70.toInt(), 0xc76c51a3.toInt(), 0xd192e819.toInt(), 0xd6990624.toInt(), 0xf40e3585.toInt(), 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814.toInt(), 0x8cc70208.toInt(), 0x90befffa.toInt(), 0xa4506ceb.toInt(), 0xbef9a3f7.toInt(), 0xc67178f2.toInt(),
)

fun sha256(data: ByteArray): ByteArray {
    val h = intArrayOf(0x6a09e667, 0xbb67ae85.toInt(), 0x3c6ef372, 0xa54ff53a.toInt(), 0x510e527f, 0x9b05688c.toInt(), 0x1f83d9ab, 0x5be0cd19)
    val m = pad(data)
    val w = IntArray(64)
    for (blk in 0 until m.size / 64) {
        for (i in 0 until 16) w[i] = word(m, blk * 64 + i * 4)
        for (i in 16 until 64) {
            val s0 = rotr(w[i - 15], 7) xor rotr(w[i - 15], 18) xor (w[i - 15] ushr 3)
            val s1 = rotr(w[i - 2], 17) xor rotr(w[i - 2], 19) xor (w[i - 2] ushr 10)
            w[i] = w[i - 16] + s0 + w[i - 7] + s1
        }
        var a = h[0]; var b = h[1]; var c = h[2]; var d = h[3]; var e = h[4]; var f = h[5]; var g = h[6]; var hh = h[7]
        for (i in 0 until 64) {
            val s1 = rotr(e, 6) xor rotr(e, 11) xor rotr(e, 25)
            val ch = (e and f) xor (e.inv() and g)
            val t1 = hh + s1 + ch + K256[i] + w[i]
            val s0 = rotr(a, 2) xor rotr(a, 13) xor rotr(a, 22)
            val maj = (a and b) xor (a and c) xor (b and c)
            val t2 = s0 + maj
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh
    }
    return bytes(h)
}

fun ByteArray.hex(): String {
    val digits = "0123456789abcdef"
    val sb = StringBuilder(size * 2)
    for (b in this) { sb.append(digits[(b.toInt() shr 4) and 15]); sb.append(digits[b.toInt() and 15]) }
    return sb.toString()
}
