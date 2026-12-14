import QtQuick
Card {
    id: chart
    property var samples: []
    property int validCount: 0
    onSamplesChanged: plot.requestPaint()
    Canvas {
        id: plot; anchors.fill: parent; anchors.margins: 8
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const points = chart.samples || []
            let xmax = 1, ymax = 1, count = 0
            for (let s of points) {
                xmax = Math.max(xmax, s.elapsedMs / 1000)
                if (s.voltageV !== null && s.voltageV !== undefined) { ymax = Math.max(ymax, s.voltageV); count++ }
            }
            chart.validCount = count
            const left = 48, right = width - 12, top = 26, bottom = height - 26
            ctx.strokeStyle = "#2b3d54"; ctx.fillStyle = "#8da6c4"; ctx.font = Qt.platform.os === "windows" ? '11px "Segoe UI"' : '11px "Noto Sans"'
            for (let i = 0; i < 3; i++) {
                const y = bottom - (bottom - top) * i / 2
                ctx.beginPath(); ctx.moveTo(left,y); ctx.lineTo(right,y); ctx.stroke()
                ctx.fillText(Math.round(ymax*i/2).toString(),3,y+4)
            }
            ctx.fillText("V mesurés",3,14); ctx.fillText("0 s",left,bottom+18); ctx.fillText(xmax.toFixed(1)+" s",right-40,bottom+18)
            ctx.strokeStyle = "#55dbb7"; ctx.lineWidth = 2; ctx.beginPath()
            let connected = false
            for(let s of points) {
                if(s.voltageV === null || s.voltageV === undefined) { connected = false; continue }
                const x = left + (right-left)*(s.elapsedMs/1000)/xmax
                const y = bottom - (bottom-top)*s.voltageV/ymax
                if(connected) ctx.lineTo(x,y); else ctx.moveTo(x,y)
                connected = true
            }
            ctx.stroke(); ctx.fillStyle = "#55dbb7"
            for(let s of points) {
                if(s.voltageV === null || s.voltageV === undefined) continue
                ctx.beginPath(); ctx.arc(left+(right-left)*(s.elapsedMs/1000)/xmax,bottom-(bottom-top)*s.voltageV/ymax,3,0,Math.PI*2); ctx.fill()
            }
        }
    }
    Text { anchors.centerIn: parent; text: "Aucune tension mesurée disponible"; color: "#94abc5"; font.pixelSize: 12; visible: chart.validCount === 0 }
}
