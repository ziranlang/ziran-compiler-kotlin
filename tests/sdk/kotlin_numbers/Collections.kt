package xyz.waozi.sleep

fun main() {
    var seen = 0
    val limited = sequenceOf(3, 1, 2, 8).map { seen += 1; it }.drop(1).take(2)
    println(seen)
    println(limited.joinToString("|"))
    println(seen)
    println(sequenceOf(1, 2, 3).runningFold(10) { acc, n -> acc + n }.take(3).joinToString())
    println(intArrayOf(1, 2, 3).sliceArray(listOf(2, 0, 2)).joinToString())
    println(sequenceOf(1, 3, 5).last { it < 5 })
    println("abca".singleOrNull { it == 'a' })
    println(kotlin.math.atanh(0.5))
}
