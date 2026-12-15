package dev.m5stopwatch.modular.ui

import androidx.compose.foundation.layout.*
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.input.*
import androidx.compose.ui.unit.dp
import java.util.Locale

fun tr(en: String,it: String)=if(Locale.getDefault().language=="it") it else en
val LocalAvailable=staticCompositionLocalOf { true }
@Composable fun Section(title: String, subtitle: String?=null, content: @Composable ColumnScope.()->Unit) {
    Card(Modifier.fillMaxWidth(),colors=CardDefaults.cardColors(containerColor=Color(0xFF1B2B43))) {
        Column(Modifier.padding(20.dp),verticalArrangement=Arrangement.spacedBy(12.dp)) {
            Text(title,style=MaterialTheme.typography.titleLarge)
            if(subtitle!=null) Text(subtitle,style=MaterialTheme.typography.bodyMedium,color=MaterialTheme.colorScheme.onSurfaceVariant)
            content()
        }
    }
}
@Composable fun Editor(label: String,value: String,onValue: (String)->Unit,secret: Boolean=false,numeric: Boolean=false,multiline: Boolean=false) {
    OutlinedTextField(value,onValue,Modifier.fillMaxWidth(),label={ Text(label) },singleLine=!multiline,minLines=if(multiline)3 else 1,
        visualTransformation=if(secret) PasswordVisualTransformation() else VisualTransformation.None,
        keyboardOptions=KeyboardOptions(keyboardType=if(numeric) KeyboardType.Number else if(secret) KeyboardType.Password else KeyboardType.Text))
}
@Composable fun Action(label: String,enabled: Boolean=LocalAvailable.current,onClick: ()->Unit) { Button(onClick,Modifier.fillMaxWidth(),enabled=enabled) { Text(label) } }
@Composable fun Toggle(label: String,checked: Boolean,onChecked: (Boolean)->Unit,enabled: Boolean=true) {
    Row(Modifier.fillMaxWidth(),horizontalArrangement=Arrangement.SpaceBetween) { Text(label,Modifier.weight(1f).padding(top=12.dp));Switch(checked,onChecked,enabled=enabled) }
}
@Composable fun ErrorText(value: String) { if(value.isNotEmpty()) Text(value,color=MaterialTheme.colorScheme.secondary,style=MaterialTheme.typography.bodySmall) }
