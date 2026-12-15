package dev.m5stopwatch.modular.data

import android.content.Context
import android.net.Uri
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.currentCoroutineContext
import kotlinx.coroutines.ensureActive
import kotlinx.coroutines.withContext
import org.json.JSONObject
import org.vosk.Model
import org.vosk.Recognizer
import java.io.File
import java.util.zip.ZipInputStream

class OfflineTranscriber(private val context: Context) {
    private val directory get()=File(context.filesDir,"speech-model")
    fun ready()=File(directory,"conf/model.conf").isFile && File(directory,"am/final.mdl").isFile
    suspend fun importModel(uri: Uri)=withContext(Dispatchers.IO) {
        val temp=File(context.cacheDir,"model-${System.currentTimeMillis()}").apply { mkdirs() }
        try {
            var total=0L;var count=0
            context.contentResolver.openInputStream(uri).use { input ->
                requireNotNull(input)
                ZipInputStream(input).use { zip ->
                    while(true) {
                        currentCoroutineContext().ensureActive()
                        val entry=zip.nextEntry ?: break
                        require(++count<=10_000 && entry.name.length<=512)
                        val output=File(temp,entry.name).canonicalFile
                        require(output.path.startsWith(temp.canonicalPath+File.separator)) { "Invalid model archive path" }
                        if(entry.isDirectory) output.mkdirs() else {
                            output.parentFile?.mkdirs()
                            output.outputStream().use { file -> val buffer=ByteArray(32768)
                                while(true) { currentCoroutineContext().ensureActive();val n=zip.read(buffer);if(n<0) break;total+=n;require(total<=1024L*1024*1024) { "Model exceeds 1 GiB" };file.write(buffer,0,n) }
                            }
                        }
                    }
                }
            }
            val source=temp.walkTopDown().maxDepth(3).firstOrNull { it.isDirectory && File(it,"conf/model.conf").isFile && File(it,"am/final.mdl").isFile } ?: error("Select a Vosk speech-model ZIP")
            val old=File(context.filesDir,"speech-model-old");old.deleteRecursively()
            if(directory.exists()) check(directory.renameTo(old))
            if(!source.renameTo(directory)) { old.renameTo(directory);error("Cannot install speech model") }
            old.deleteRecursively()
        } finally { temp.deleteRecursively() }
    }
    suspend fun transcribe(file: File): String=withContext(Dispatchers.IO) {
        check(ready()) { "Import a Vosk language model first" }
        file.inputStream().use { input ->
            val header=ByteArray(44);check(input.read(header)==44 && header.copyOfRange(0,4).toString(Charsets.US_ASCII)=="RIFF")
            fun u16(at: Int)=(header[at].toInt() and 255) or ((header[at+1].toInt() and 255) shl 8)
            check(u16(20)==1 && u16(22)==1 && u16(24)==16000 && u16(34)==16) { "Expected mono 16 kHz PCM recording" }
            val model=try {Model(directory.absolutePath)} catch(error: LinkageError) {throw IllegalStateException("Offline speech is unavailable on this device",error)}
            try {
                val recognizer=Recognizer(model,16000f)
                try {
                    val result=mutableListOf<String>();val buffer=ByteArray(8000)
                    while(true) { currentCoroutineContext().ensureActive();val n=input.read(buffer);if(n<0) break;if(recognizer.acceptWaveForm(buffer,n)) result+=JSONObject(recognizer.result).optString("text") }
                    result+=JSONObject(recognizer.finalResult).optString("text")
                    result.filter { it.isNotBlank() }.joinToString(" ").also { File(file.parentFile,file.nameWithoutExtension+".txt").writeText(it) }
                } finally { recognizer.close() }
            } finally { model.close() }
        }
    }
}
