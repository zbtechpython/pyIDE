package com.zb.pyide

import android.app.Activity
import android.graphics.Typeface
import android.os.Bundle
import android.util.Log
import android.widget.ScrollView
import android.widget.TextView
import java.io.File

class MainActivity : Activity() {

    companion object {
        private const val TAG = "PyBridge"
        init {
            System.loadLibrary("python3.13")
            System.loadLibrary("zapide")
        }
    }

    external fun runPython(homeDir: String, code: String): String

    private lateinit var output: TextView

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        output = TextView(this).apply {
            setPadding(32, 32, 32, 32)
            textSize = 14f
            typeface = Typeface.MONOSPACE
        }
        setContentView(ScrollView(this).apply { addView(output) })

        Thread {
            val home = prepareStdlib()
            val result = runPython(home, "print('hello')")
            Log.i(TAG, result)
            runOnUiThread { output.text = result }
        }.start()
    }

    private fun prepareStdlib(): String {
        val dest = File(filesDir, "python313")
        val marker = File(dest, ".ok")
        if (!marker.exists()) {
            dest.deleteRecursively()
            copyAssets("python313", dest)
            marker.createNewFile()
        }
        return dest.absolutePath
    }

    private fun copyAssets(path: String, dest: File) {
        val children = assets.list(path) ?: emptyArray()
        if (children.isEmpty()) {
            dest.parentFile?.mkdirs()
            assets.open(path).use { input -> dest.outputStream().use { input.copyTo(it) } }
        } else {
            dest.mkdirs()
            for (child in children) copyAssets("$path/$child", File(dest, child))
        }
    }
}
