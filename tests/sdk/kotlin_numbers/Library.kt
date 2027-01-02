package xyz.waozi.sleep

import kotlin.math.round

fun main() {
    print("sum=")
    println(floatArrayOf(1.5f, 2.5f).sum())
    println(shortArrayOf(-1, 2).average())
    println(charArrayOf('a', 'Ω').last())
    println(17.5f / 3)
    println(1.0e7)
    println(-0.0)
    println(kotlin.math.log2(17.5))
    println(round(2.5))
    println(round(-1.5))
    println(2147483647.inc())
    println(4294967296L.inv())
    println("-128".toByte())
    println("32767".toShort())
    try { println("128".toByte()) } catch (e: NumberFormatException) { println("byte overflow") }
    try { println("-32769".toShort()) } catch (e: NumberFormatException) { println("short overflow") }
}
