package dev.m5stopwatch.modular.ui

import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import dev.m5stopwatch.modular.data.DeviceRepository
import org.json.JSONObject
import org.json.JSONArray

@OptIn(ExperimentalLayoutApi::class)
@Composable internal fun BenchControls(repo: DeviceRepository,state: JSONObject,pins: List<JSONObject>,selected: Int) {
    val bench=state.optJSONObject("bench")?:JSONObject()
    var rPin by rememberSaveable { mutableIntStateOf(3) }
    var gPin by rememberSaveable { mutableIntStateOf(4) }
    var bPin by rememberSaveable { mutableIntStateOf(5) }
    var anode by rememberSaveable { mutableStateOf(false) }
    var red by rememberSaveable { mutableFloatStateOf(128f) }
    var green by rememberSaveable { mutableFloatStateOf(0f) }
    var blue by rememberSaveable { mutableFloatStateOf(0f) }
    Section(tr("4-leg RGB LED","LED RGB a 4 piedini"),tr("One resistor per color. Common GND: cathode; common 3.3V: anode. Never common 5V directly.","Una resistenza per colore. Comune GND: catodo; comune 3.3V: anodo. Mai comune 5V direttamente.")) {
        Toggle(tr("Common anode (+3.3V)","Anodo comune (+3.3V)"),anode,{anode=it})
        for(channel in 0..2) {
            Text(listOf("R","G","B")[channel])
            FlowRow(horizontalArrangement=Arrangement.spacedBy(4.dp)) {
                pins.forEach { p -> val n=p.optInt("gpio");val active=listOf(rPin,gPin,bPin)[channel]
                    FilterChip(active==n,{when(channel){0->rPin=n;1->gPin=n;else->bPin=n}},{Text("G$n")}) }
            }
        }
        Text("R ${red.toInt()} / G ${green.toInt()} / B ${blue.toInt()}")
        Slider(red,{red=it},valueRange=0f..255f);Slider(green,{green=it},valueRange=0f..255f);Slider(blue,{blue=it},valueRange=0f..255f)
        Action(tr("Apply RGB","Applica RGB")) {repo.gpioBench(JSONObject().put("action","rgb").put("r_pin",rPin).put("g_pin",gPin).put("b_pin",bPin).put("common_anode",anode).put("r",red.toInt()).put("g",green.toInt()).put("b",blue.toInt()))}
        Action(tr("Release RGB pins","Libera pin RGB")) {repo.gpioBench(JSONObject().put("action","rgb_stop"))}
    }
    var reference by rememberSaveable { mutableStateOf("1000") }
    var supply by rememberSaveable { mutableStateOf("3300") }
    Section(tr("Component tester","Tester componenti"),tr("Unpowered, isolated parts only. External resistor: 3.3V → known resistor → ADC node → DUT → GND. Selected ADC pin: G","Solo componenti isolati e non alimentati. Circuito: 3.3V → resistenza nota → nodo ADC → componente → GND. Pin ADC selezionato: G")+selected) {
        Editor(tr("Reference resistor (ohms)","Resistenza nota (ohm)"),reference,{reference=it},numeric=true)
        Editor(tr("Measured supply (mV)","Alimentazione misurata (mV)"),supply,{supply=it},numeric=true)
        for(mode in listOf("resistance","diode")) Action(if(mode=="resistance") tr("Measure resistance","Misura resistenza") else tr("Measure diode forward drop","Misura caduta diodo")) {
            repo.gpioBench(JSONObject().put("action","meter").put("mode",mode).put("pin",selected).put("reference_ohms",reference.toIntOrNull()?:0).put("supply_mv",supply.toIntOrNull()?:0))
        }
        Text(tr("Near-ground/open readings are inconclusive; reverse the diode manually and compare. This is not a calibrated multimeter.","Valori prossimi a massa o al limite non sono conclusivi; inverti manualmente il diodo e confronta. Non è un multimetro calibrato."))
    }
    var sensor by rememberSaveable { mutableStateOf("sht3x") }
    var address by rememberSaveable { mutableStateOf("44") }
    Section(tr("Sensor reader","Lettore sensori"),tr("Named drivers only; raw analog voltage and digital level do not decode arbitrary sensors.","Solo driver elencati; tensione analogica e livello digitale non decodificano qualsiasi sensore.")) {
        FlowRow(horizontalArrangement=Arrangement.spacedBy(4.dp)) {
            listOf("sht3x","aht20","bh1750","dht11","dht22","analog","digital").forEach { kind -> FilterChip(sensor==kind,{sensor=kind;address=when(kind){"sht3x"->"44";"aht20"->"38";"bh1750"->"23";else->address}},{Text(kind)}) }
        }
        Editor(tr("I2C address (hex)","Indirizzo I2C (hex)"),address,{address=it})
        Text(tr("Grove: SDA=10, SCL=11. DHT/raw input uses selected pin G","Grove: SDA=10, SCL=11. DHT/ingresso usa pin selezionato G")+selected)
        Action(tr("Read sensor once","Leggi sensore")) {repo.gpioBench(JSONObject().put("action","sensor").put("sensor",sensor).put("address",address.removePrefix("0x").toIntOrNull(16)?:0).put("pin",selected))}
    }
    val result=bench.optJSONObject("result")
    if(result!=null && result.length()>0) Section(tr("Last measurement","Ultima misura"),tr("Snapshot; press Read to refresh.","Istantanea; premi Leggi per aggiornare.")) {
        for(key in result.keys()) Text("$key: ${result.opt(key)}")
    }
    var rx by rememberSaveable { mutableStateOf("10") }
    var tx by rememberSaveable { mutableStateOf("11") }
    var hex by rememberSaveable { mutableStateOf("0x20DF10EF") }
    var raw by rememberSaveable { mutableStateOf("") }
    var carrier by rememberSaveable { mutableStateOf("38") }
    var rawError by rememberSaveable { mutableStateOf(false) }
    val ir=bench.optJSONObject("ir")?:JSONObject()
    Section(tr("Infrared workbench","Banco infrarossi"),tr("External demodulating receiver + transistor-driven IR LED/module required. NEC hex is protocol-specific; other remotes need raw timings.","Servono ricevitore demodulante e LED IR con driver/modulo. Hex NEC dipende dal protocollo; altri telecomandi richiedono tempi raw.")) {
        Editor("RX GPIO",rx,{rx=it},numeric=true);Editor("TX GPIO",tx,{tx=it},numeric=true)
        Action(tr("Listen IR","Ascolta IR")){repo.gpioBench(JSONObject().put("action","ir_listen").put("pin",rx.toIntOrNull()?:-1))}
        Action(tr("Stop receiver","Ferma ricevitore")){repo.gpioBench(JSONObject().put("action","ir_stop"))}
        Text("${ir.optString("protocol")} ${ir.optString("hex")} · ${ir.optInt("bits")} bits · ${ir.optInt("frames")} frames")
        if(ir.optBoolean("overflow")) Text(tr("Capture overflow: do not replay this frame.","Cattura troncata: non riprodurre questo frame."))
        Action(tr("Copy captured code/timings into fields","Copia cattura nei campi"),enabled=LocalAvailable.current && !ir.optBoolean("overflow") && ir.optInt("frames")>0) {
            hex=ir.optString("hex").takeLast(8)
            raw=ir.optJSONArray("raw_us")?.let { a -> (0 until a.length()).joinToString(","){a.optInt(it).toString()} }?:""
        }
        Editor(tr("NEC raw hex (max 8 digits)","Hex NEC raw (max 8 cifre)"),hex,{hex=it})
        Action(tr("Send NEC hex","Invia hex NEC")){repo.gpioBench(JSONObject().put("action","ir_send").put("pin",tx.toIntOrNull()?:-1).put("hex",hex))}
        Editor(tr("Raw microseconds, comma-separated","Microsecondi raw, separati da virgola"),raw,{raw=it.take(1600)})
        Editor(tr("Carrier kHz","Portante kHz"),carrier,{carrier=it},numeric=true)
        if(rawError) Text(tr("Enter comma-separated integer timings.","Inserisci tempi interi separati da virgola."))
        Action(tr("Send raw timings","Invia tempi raw")) {
            val timings=raw.split(',').map {it.trim().toIntOrNull()}
            rawError=timings.any {it==null}
            if(!rawError) repo.gpioBench(JSONObject().put("action","ir_raw").put("pin",tx.toIntOrNull()?:-1).put("khz",carrier.toIntOrNull()?:0).put("raw_us",JSONArray(timings)))
        }
    }
}
