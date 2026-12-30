package air.wrangler

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.app.AlertDialog
import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.ContentValues
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageInstaller
import android.content.pm.PackageManager
import android.graphics.Color
import android.graphics.drawable.GradientDrawable
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import android.net.Uri
import android.net.wifi.WifiNetworkSpecifier
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.MediaStore
import android.provider.Settings
import android.text.InputType
import android.view.Gravity
import android.view.ViewGroup.LayoutParams.MATCH_PARENT
import android.view.ViewGroup.LayoutParams.WRAP_CONTENT
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.net.HttpURLConnection
import java.net.URL
import java.security.MessageDigest
import kotlin.concurrent.thread

/**
 * 1.1.0, owner: the phone updates all three (docs/links.md): this app, the main unit and the remote.
 * The latest release's manifest.txt (tools/make_manifest.py) gives the one version number and each file's size and
 * SHA-256; every download is checked against it.
 *  - this app: the APK through the system installer (PackageInstaller; same signing key, Android asks to confirm)
 *  - the main unit: INPUT 15 asks for the update offer, OTAKEY gives the one-time Wi-Fi key, INPUT 14 says go; the main
 *    unit drops Bluetooth and opens its access point, the phone joins it and POSTs wrangler_air.bin to /update
 *  - the remote: PHONE UPDATE in its service menu opens "WranglerRemote" with a code on its screen; the phone joins with
 *    that code and POSTs the main unit's file (/main, carried to the car) and the remote's own (/remote)
 *  - the main unit's file can also be saved to Downloads, for the old way (WIFI UPDATE + a browser)
 */
class UpdatesActivity : Activity() {
    private val repo = "avolkoff-wq/wrangler-onboard-air"
    private val ui = Handler(Looper.getMainLooper())
    private lateinit var info: TextView
    private lateinit var log: TextView
    private val buttons = mutableListOf<Button>()

    private class Asset(val name: String, val len: Int, val sha: String)
    private var latest = ""; private val assets = HashMap<String, Asset>()
    private var mainVer = ""
    private var busy = false

    override fun onCreate(b: Bundle?) {
        super.onCreate(b)
        window.statusBarColor = Color.BLACK; window.navigationBarColor = Color.BLACK
        val dp = resources.displayMetrics.density
        val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding((20 * dp).toInt(), (24 * dp).toInt(), (20 * dp).toInt(), (24 * dp).toInt()) }
        col.addView(TextView(this).apply { text = "Versions"; textSize = 26f; setTextColor(Color.WHITE) })
        info = TextView(this).apply { textSize = 16f; setTextColor(0xFFEBEBF5.toInt()); setPadding(0, (12 * dp).toInt(), 0, (12 * dp).toInt()) }
        col.addView(info)
        fun button(t: String, f: () -> Unit) = Button(this).apply {
            text = t; isAllCaps = false; textSize = 16f; setTextColor(Color.WHITE)
            background = GradientDrawable().apply { cornerRadius = 14 * dp; setColor(0xFF2C2C2E.toInt()) }
            setOnClickListener { if (!busy) f() }
            col.addView(this, LinearLayout.LayoutParams(MATCH_PARENT, WRAP_CONTENT).apply { topMargin = (10 * dp).toInt() })
            buttons += this
        }
        button("Check GitHub") { check() }
        button("Update this app") { updateApp() }
        button("Update the main unit") { updateMain() }
        button("Update the remote") { askRemoteCode() }
        button("Save the main unit file to Downloads") { saveMainFile() }
        log = TextView(this).apply { textSize = 14f; setTextColor(0xFFAEAEB2.toInt()); setPadding(0, (16 * dp).toInt(), 0, 0) }
        col.addView(log)
        setContentView(ScrollView(this).apply { setBackgroundColor(Color.BLACK); addView(col) })
        check()
    }

    // ---------- versions ----------
    private fun appVer(): String = packageManager.getPackageInfo(packageName, 0).versionName ?: "?"
    private fun vnum(v: String): Long { val p = v.trim().split(".").map { it.toIntOrNull() ?: 0 } + listOf(0, 0, 0); return p[0] * 1_000_000L + p[1] * 1000L + p[2] }
    private fun newer(a: String, b: String) = a.isNotEmpty() && vnum(a) > vnum(b)
    private fun showInfo() = ui.post {
        info.text = "This app  ${appVer()}\nMain unit  ${mainVer.ifEmpty { if (Link.ble?.connected == true) "reading…" else "not connected" }}\n" +
            "Remote  shown on the remote (PHONE UPDATE)\nGitHub  ${latest.ifEmpty { "–" }}"
    }
    private fun say(t: String) = ui.post { log.text = t + "\n" + log.text }
    private fun work(f: () -> Unit) { busy = true; thread { try { f() } catch (e: Exception) { say("Error: ${e.message}") } finally { busy = false } } }

    private fun readMainVer(done: () -> Unit = {}) {
        val ble = Link.ble
        if (ble?.connected != true) { mainVer = ""; showInfo(); done(); return }
        ui.post { ble.readOtaKey { v -> mainVer = v?.split("\n")?.getOrNull(3) ?: ""; showInfo(); done() } }
    }

    private fun check() = work {
        say("GitHub: reading the latest release…")
        val m = String(get("https://github.com/$repo/releases/latest/download/manifest.txt"))
        assets.clear(); latest = ""
        for (l in m.lines()) {
            if (l.startsWith("version=")) latest = l.removePrefix("version=").trim()
            val p = l.trim().split(" ")
            if (p.size == 3) assets[p[0]] = Asset(p[0], p[1].toInt(), p[2].lowercase())
        }
        if (latest.isEmpty()) say("GitHub: no manifest in the latest release") else say("GitHub: $latest")
        readMainVer(); showInfo()
    }

    // ---------- downloads ----------
    private fun get(url: String): ByteArray {
        var u = URL(url)
        repeat(5) {   // GitHub answers with redirects to its file host
            val c = u.openConnection() as HttpURLConnection
            c.instanceFollowRedirects = false; c.connectTimeout = 15000; c.readTimeout = 30000
            val code = c.responseCode
            if (code in 300..399) { u = URL(u, c.getHeaderField("Location")); c.disconnect(); return@repeat }
            if (code != 200) throw Exception("HTTP $code for ${u.path.substringAfterLast('/')}")
            return c.inputStream.use { it.readBytes() }
        }
        throw Exception("too many redirects")
    }
    private fun file(name: String): ByteArray {
        if (latest.isEmpty()) throw Exception("check GitHub first")
        val a = assets[name] ?: throw Exception("$name is not in release $latest")
        say("Downloading $name…")
        val d = get("https://github.com/$repo/releases/latest/download/$name")
        val sha = MessageDigest.getInstance("SHA-256").digest(d).joinToString("") { "%02x".format(it) }
        if (d.size != a.len || sha != a.sha) throw Exception("$name does not match the manifest, not used")
        say("$name: ${d.size / 1024} kB, checksum ok")
        return d
    }

    // ---------- this app ----------
    @SuppressLint("UnspecifiedImmutableFlag")
    private fun updateApp() {
        if (!packageManager.canRequestPackageInstalls()) {
            say("Allow this app to install updates, then press again")
            startActivity(Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:$packageName"))); return
        }
        work {
            if (!newer(latest, appVer())) { say("This app is already ${appVer()}"); return@work }
            val apk = file("WranglerAir.apk")
            val pi = packageManager.packageInstaller
            val id = pi.createSession(PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL))
            pi.openSession(id).use { s ->
                s.openWrite("app", 0, apk.size.toLong()).use { it.write(apk); s.fsync(it) }
                val act = "air.wrangler.INSTALLED"
                registerReceiver(object : BroadcastReceiver() {
                    override fun onReceive(c: Context, i: Intent) {
                        when (i.getIntExtra(PackageInstaller.EXTRA_STATUS, -99)) {
                            PackageInstaller.STATUS_PENDING_USER_ACTION -> {
                                @Suppress("DEPRECATION") val confirm = i.getParcelableExtra<Intent>(Intent.EXTRA_INTENT)
                                confirm?.let { startActivity(it.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)) }
                            }
                            PackageInstaller.STATUS_SUCCESS -> say("App updated")
                            else -> say("App not installed: ${i.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE)}")
                        }
                    }
                }, IntentFilter(act), RECEIVER_EXPORTED)
                val p = PendingIntent.getBroadcast(this, id, Intent(act).setPackage(packageName), PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_MUTABLE)
                s.commit(p.intentSender)
            }
            say("Installing ${latest}: confirm on the screen")
        }
    }

    // ---------- Wi-Fi to a device's own access point ----------
    private fun needWifiPermission(): Boolean {
        if (checkSelfPermission(Manifest.permission.NEARBY_WIFI_DEVICES) == PackageManager.PERMISSION_GRANTED) return false
        requestPermissions(arrayOf(Manifest.permission.NEARBY_WIFI_DEVICES), 7); say("Allow nearby Wi-Fi devices, then press again"); return true
    }
    /** joins ssid (the phone asks to confirm), runs f on that network, leaves it again */
    private fun onWifi(ssid: String, pass: String, f: (Network) -> Unit) {
        val cm = getSystemService(ConnectivityManager::class.java)
        val req = NetworkRequest.Builder().addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
            .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
            .setNetworkSpecifier(WifiNetworkSpecifier.Builder().setSsid(ssid).setWpa2Passphrase(pass).build()).build()
        val lock = Object(); var net: Network? = null; var failed = false
        val cb = object : ConnectivityManager.NetworkCallback() {
            override fun onAvailable(n: Network) { synchronized(lock) { net = n; lock.notifyAll() } }
            override fun onUnavailable() { synchronized(lock) { failed = true; lock.notifyAll() } }
        }
        say("Wi-Fi: joining $ssid…")
        cm.requestNetwork(req, cb, 60000)
        try {
            synchronized(lock) { val t0 = System.currentTimeMillis(); while (net == null && !failed && System.currentTimeMillis() - t0 < 65000) lock.wait(1000) }
            val n = net ?: throw Exception("$ssid not joined")
            f(n)
        } finally { try { cm.unregisterNetworkCallback(cb) } catch (_: Exception) {} }
    }
    /** a multipart upload like the browser form; returns the answer text */
    private fun post(n: Network, url: String, name: String, data: ByteArray): String {
        val bnd = "----wa1phone"
        val head = "--$bnd\r\nContent-Disposition: form-data; name=\"fw\"; filename=\"$name\"\r\nContent-Type: application/octet-stream\r\n\r\n".toByteArray()
        val tail = "\r\n--$bnd--\r\n".toByteArray()
        val c = n.openConnection(URL(url)) as HttpURLConnection
        c.requestMethod = "POST"; c.doOutput = true; c.connectTimeout = 10000; c.readTimeout = 60000
        c.setRequestProperty("Content-Type", "multipart/form-data; boundary=$bnd")
        c.setFixedLengthStreamingMode(head.size + data.size + tail.size)
        c.outputStream.use { o ->
            o.write(head)
            var at = 0; var last = 0L
            while (at < data.size) {
                val k = minOf(8192, data.size - at); o.write(data, at, k); at += k
                if (System.currentTimeMillis() - last > 700) { last = System.currentTimeMillis(); say("  $name ${at / 1024} / ${data.size / 1024} kB") }
            }
            o.write(tail)
        }
        val code = c.responseCode
        val body = (if (code < 400) c.inputStream else c.errorStream)?.use { String(it.readBytes()) } ?: ""
        c.disconnect()
        return "$code $body".trim()
    }

    // ---------- the main unit ----------
    private fun updateMain() {
        if (needWifiPermission()) return
        val ble = Link.ble
        if (ble?.connected != true) { say("Main unit: not connected over Bluetooth"); return }
        work {
            val wait = Object(); var key: String? = null
            fun readKey(): String? { key = null; var got = false; ui.post { ble.readOtaKey { v -> synchronized(wait) { key = v; got = true; wait.notifyAll() } } }
                synchronized(wait) { val t0 = System.currentTimeMillis(); while (!got && System.currentTimeMillis() - t0 < 5000) wait.wait(500) }; return key }
            mainVer = readKey()?.split("\n")?.getOrNull(3) ?: ""; showInfo()
            if (!newer(latest, mainVer)) { say("Main unit is already ${mainVer.ifEmpty { "?" }}"); return@work }
            val bin = file("wrangler_air.bin")
            say("Main unit: asking for the update (its screen shows UPDATE FROM PHONE)")
            ui.post { ble.send(Ble.OFFER_ASK) }
            val t0 = System.currentTimeMillis()
            while (Link.state?.offer != true && System.currentTimeMillis() - t0 < 10000) Thread.sleep(200)
            if (Link.state?.offer != true) throw Exception("the main unit did not open the update (on the main screen, nothing running?)")
            val p = readKey()?.split("\n") ?: throw Exception("no key from the main unit")
            if (p.size < 4 || p[1].isEmpty() || p[2].isEmpty()) throw Exception("no key from the main unit")
            ui.post { ble.send(Ble.OFFER_GO) }
            Thread.sleep(2500)                                     // the main unit drops Bluetooth and opens its access point
            onWifi(p[1], p[2]) { n -> say("Main unit: " + post(n, "http://192.168.4.1/update", "wrangler_air.bin", bin)) }
            say("Main unit restarts with $latest and reconnects by itself")
            mainVer = ""
        }
    }

    // ---------- the remote ----------
    private fun askRemoteCode() {
        if (needWifiPermission()) return
        val e = EditText(this).apply { inputType = InputType.TYPE_CLASS_NUMBER; hint = "8 digits"; gravity = Gravity.CENTER }
        AlertDialog.Builder(this).setTitle("On the remote: menu, PHONE UPDATE. Type the code it shows")
            .setView(e).setNegativeButton("Cancel", null)
            .setPositiveButton("Update") { _, _ -> updateRemote(e.text.toString().trim()) }.show()
    }
    private fun updateRemote(code: String) {
        if (code.length != 8) { say("The code has 8 digits"); return }
        work {
            val mainBin = file("wrangler_air.bin")
            val a = assets["wrangler_air.bin"]!!
            onWifi("WranglerRemote", code) { n ->
                // 1.2.0: which remote this is: the DinMeter remote takes wrangler_remote.bin, remote 2 wrangler_knob.bin
                val hello = (n.openConnection(URL("http://192.168.4.1/")) as HttpURLConnection).run { connectTimeout = 8000; readTimeout = 8000; inputStream.use { String(it.readBytes()) } }
                val remName = Regex("file=(\\S+?\\.bin)").find(hello)?.groupValues?.get(1) ?: "wrangler_remote.bin"
                say("Remote: $hello")
                val remBin = file(remName)
                say("Remote, the main unit's file: " + post(n, "http://192.168.4.1/main?ver=$latest&len=${a.len}&sha=${a.sha}", "wrangler_air.bin", mainBin))
                say("Remote, its own file: " + post(n, "http://192.168.4.1/remote?len=${remBin.size}", remName, remBin))
            }
            say("The remote restarts with $latest and carries the main unit's $latest to the car (CONNECT > UPDATE FROM REMOTE)")
        }
    }

    // ---------- the old way ----------
    private fun saveMainFile() = work {
        val bin = file("wrangler_air.bin")
        val v = ContentValues().apply {
            put(MediaStore.Downloads.DISPLAY_NAME, "wrangler_air_$latest.bin"); put(MediaStore.Downloads.MIME_TYPE, "application/octet-stream")
        }
        val uri = contentResolver.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, v) ?: throw Exception("Downloads not writable")
        contentResolver.openOutputStream(uri)!!.use { it.write(bin) }
        say("Saved to Downloads: wrangler_air_$latest.bin. Main unit: MENU > CONNECT > WIFI UPDATE, join WranglerAir, open 192.168.4.1, choose the file")
    }
}
