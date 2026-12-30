import java.time.LocalDate
import java.net.URI
import android.view.View.MeasureSpec

fun main() {
    val lock = Any()
    synchronized(lock) { println(Thread.holdsLock(lock)) }
    println(LocalDate.parse("2024-02-29").plusDays(1).toString())
    println(URI("https://waozi.xyz/path").host)
    println(MeasureSpec::class.java.name)
    println("aé九!".count(Char::isLetterOrDigit))
}
