import QtQuick

/*
 * Canvas-drawn line icon set. Keeps the shell free of raster assets and lets
 * every glyph follow the active theme color. Sizes are drawn on a 24x24 grid.
 */
Item {
    id: root

    property string name: "globe"
    property color color: Theme.tokens.textPrimary
    property real strokeWidth: 1.8
    property bool filled: name === "star-filled" || name === "dot"

    implicitWidth: 18
    implicitHeight: 18

    onNameChanged: canvas.requestPaint()
    onColorChanged: canvas.requestPaint()
    onStrokeWidthChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        renderStrategy: Canvas.Cooperative

        onPaint: {
            var ctx = getContext("2d");
            ctx.reset();
            ctx.clearRect(0, 0, canvas.width, canvas.height);

            var size = Math.min(canvas.width, canvas.height);
            var s = size / 24;
            ctx.save();
            ctx.translate((canvas.width - size) / 2, (canvas.height - size) / 2);
            ctx.scale(s, s);
            ctx.lineWidth = root.strokeWidth;
            ctx.lineCap = "round";
            ctx.lineJoin = "round";
            ctx.strokeStyle = root.color;
            ctx.fillStyle = root.color;

            var n = root.name;

            function stroke() { ctx.stroke(); }
            function dot(x, y) {
                ctx.beginPath();
                ctx.arc(x, y, 1.15, 0, Math.PI * 2);
                ctx.fill();
            }
            function arrowHead(x, y, dir) {
                ctx.beginPath();
                if (dir === "left") {
                    ctx.moveTo(x + 4, y - 4); ctx.lineTo(x, y); ctx.lineTo(x + 4, y + 4);
                } else if (dir === "right") {
                    ctx.moveTo(x - 4, y - 4); ctx.lineTo(x, y); ctx.lineTo(x - 4, y + 4);
                } else if (dir === "down") {
                    ctx.moveTo(x - 4, y - 4); ctx.lineTo(x, y); ctx.lineTo(x + 4, y - 4);
                } else {
                    ctx.moveTo(x - 4, y + 4); ctx.lineTo(x, y); ctx.lineTo(x + 4, y + 4);
                }
                stroke();
            }

            if (n === "back") {
                ctx.beginPath();
                ctx.moveTo(14.5, 5.5); ctx.lineTo(8, 12); ctx.lineTo(14.5, 18.5);
                stroke();
            } else if (n === "forward") {
                ctx.beginPath();
                ctx.moveTo(9.5, 5.5); ctx.lineTo(16, 12); ctx.lineTo(9.5, 18.5);
                stroke();
            } else if (n === "reload") {
                ctx.beginPath();
                ctx.arc(12, 12, 7, -Math.PI * 0.35, Math.PI * 1.45);
                stroke();
                ctx.beginPath();
                ctx.moveTo(12.2, 2.6); ctx.lineTo(16.6, 5.1); ctx.lineTo(12.0, 7.4);
                stroke();
            } else if (n === "stop") {
                ctx.beginPath();
                ctx.moveTo(7, 7); ctx.lineTo(17, 17);
                ctx.moveTo(17, 7); ctx.lineTo(7, 17);
                stroke();
            } else if (n === "plus") {
                ctx.beginPath();
                ctx.moveTo(12, 5.5); ctx.lineTo(12, 18.5);
                ctx.moveTo(5.5, 12); ctx.lineTo(18.5, 12);
                stroke();
            } else if (n === "close" || n === "small-close") {
                var pad = n === "small-close" ? 2.5 : 0;
                ctx.beginPath();
                ctx.moveTo(7 + pad, 7 + pad); ctx.lineTo(17 - pad, 17 - pad);
                ctx.moveTo(17 - pad, 7 + pad); ctx.lineTo(7 + pad, 17 - pad);
                stroke();
            } else if (n === "minimize") {
                ctx.beginPath();
                ctx.moveTo(6.5, 12.5); ctx.lineTo(17.5, 12.5);
                stroke();
            } else if (n === "maximize") {
                ctx.beginPath();
                ctx.rect(7, 7, 10, 10);
                stroke();
            } else if (n === "restore") {
                ctx.beginPath();
                ctx.rect(6.5, 9, 8.5, 8.5);
                stroke();
                ctx.beginPath();
                ctx.moveTo(9.5, 6.5); ctx.lineTo(17.5, 6.5); ctx.lineTo(17.5, 14.5);
                stroke();
            } else if (n === "star") {
                starPath(ctx, 12, 12.3, 7.2, 3.1);
                stroke();
            } else if (n === "star-filled") {
                starPath(ctx, 12, 12.3, 7.2, 3.1);
                ctx.fill();
            } else if (n === "home") {
                ctx.beginPath();
                ctx.moveTo(4.5, 11.2); ctx.lineTo(12, 4.8); ctx.lineTo(19.5, 11.2);
                ctx.moveTo(6.5, 10.2); ctx.lineTo(6.5, 19.2); ctx.lineTo(17.5, 19.2);
                ctx.lineTo(17.5, 10.2);
                stroke();
            } else if (n === "lock") {
                ctx.beginPath();
                ctx.rect(6.5, 10.5, 11, 8.5);
                stroke();
                ctx.beginPath();
                ctx.arc(12, 10.3, 3.6, Math.PI, 0, true);
                ctx.lineTo(15.6, 10.5);
                ctx.moveTo(8.4, 10.5); ctx.lineTo(8.4, 10.3);
                stroke();
            } else if (n === "shield-off") {
                ctx.beginPath();
                ctx.moveTo(12, 3.6); ctx.lineTo(19, 6.4); ctx.lineTo(19, 11.2);
                ctx.quadraticCurveTo(19, 16.6, 12, 20.4);
                ctx.quadraticCurveTo(5, 16.6, 5, 11.2); ctx.lineTo(5, 6.4);
                ctx.closePath();
                stroke();
                ctx.beginPath();
                ctx.moveTo(9.4, 9.4); ctx.lineTo(14.6, 14.6);
                ctx.moveTo(14.6, 9.4); ctx.lineTo(9.4, 14.6);
                stroke();
            } else if (n === "globe") {
                ctx.beginPath();
                ctx.arc(12, 12, 8.2, 0, Math.PI * 2);
                stroke();
                ctx.beginPath();
                ctx.ellipse(12, 12, 3.4, 8.2, 0, 0, Math.PI * 2);
                stroke();
                ctx.beginPath();
                ctx.moveTo(3.9, 12); ctx.lineTo(20.1, 12);
                stroke();
            } else if (n === "menu") {
                for (var i = 0; i < 3; ++i) {
                    ctx.beginPath();
                    ctx.moveTo(6, 7.5 + i * 4.5);
                    ctx.lineTo(18, 7.5 + i * 4.5);
                    stroke();
                }
            } else if (n === "download") {
                ctx.beginPath();
                ctx.moveTo(12, 4.5); ctx.lineTo(12, 14.5);
                ctx.moveTo(7.6, 10.4); ctx.lineTo(12, 14.8); ctx.lineTo(16.4, 10.4);
                ctx.moveTo(5, 19.2); ctx.lineTo(19, 19.2);
                stroke();
            } else if (n === "settings") {
                ctx.beginPath();
                ctx.arc(12, 12, 2.8, 0, Math.PI * 2);
                stroke();
                ctx.beginPath();
                ctx.arc(12, 12, 6.3, 0.0, Math.PI * 2);
                stroke();
                for (var k = 0; k < 8; ++k) {
                    var a = k * Math.PI / 4;
                    ctx.beginPath();
                    ctx.moveTo(12 + Math.cos(a) * 6.3, 12 + Math.sin(a) * 6.3);
                    ctx.lineTo(12 + Math.cos(a) * 8.4, 12 + Math.sin(a) * 8.4);
                    stroke();
                }
            } else if (n === "panel") {
                ctx.beginPath();
                ctx.rect(4.5, 5.5, 15, 13);
                stroke();
                ctx.beginPath();
                ctx.moveTo(14.5, 5.5); ctx.lineTo(14.5, 18.5);
                stroke();
            } else if (n === "search") {
                ctx.beginPath();
                ctx.arc(10.8, 10.8, 5.8, 0, Math.PI * 2);
                stroke();
                ctx.beginPath();
                ctx.moveTo(15.2, 15.2); ctx.lineTo(19.2, 19.2);
                stroke();
            } else if (n === "copy") {
                ctx.beginPath();
                ctx.rect(8.5, 8.5, 9.5, 10.5);
                stroke();
                ctx.beginPath();
                ctx.moveTo(6, 15.5); ctx.lineTo(6, 5.5); ctx.lineTo(15.5, 5.5);
                stroke();
            } else if (n === "external") {
                ctx.beginPath();
                ctx.moveTo(13.5, 5); ctx.lineTo(19, 5); ctx.lineTo(19, 10.5);
                ctx.moveTo(19, 5); ctx.lineTo(11, 13);
                ctx.moveTo(16.5, 14.5); ctx.lineTo(16.5, 19); ctx.lineTo(5, 19);
                ctx.lineTo(5, 7.5); ctx.lineTo(9.5, 7.5);
                stroke();
            } else if (n === "trash") {
                ctx.beginPath();
                ctx.moveTo(5.5, 7.5); ctx.lineTo(18.5, 7.5);
                ctx.moveTo(9.5, 7.5); ctx.lineTo(9.5, 5); ctx.lineTo(14.5, 5);
                ctx.lineTo(14.5, 7.5);
                ctx.moveTo(7, 7.5); ctx.lineTo(8, 19.5); ctx.lineTo(16, 19.5);
                ctx.lineTo(17, 7.5);
                stroke();
            } else if (n === "chevron-down") {
                ctx.beginPath();
                ctx.moveTo(7, 10); ctx.lineTo(12, 15); ctx.lineTo(17, 10);
                stroke();
            } else if (n === "chevron-right") {
                ctx.beginPath();
                ctx.moveTo(10, 7); ctx.lineTo(15, 12); ctx.lineTo(10, 17);
                stroke();
            } else if (n === "clock") {
                ctx.beginPath();
                ctx.arc(12, 12, 8.2, 0, Math.PI * 2);
                stroke();
                ctx.beginPath();
                ctx.moveTo(12, 7.4); ctx.lineTo(12, 12.2); ctx.lineTo(15.4, 14.1);
                stroke();
            } else if (n === "audio") {
                ctx.beginPath();
                ctx.moveTo(5, 10); ctx.lineTo(5, 14); ctx.lineTo(8.5, 14);
                ctx.lineTo(13, 17.5); ctx.lineTo(13, 6.5); ctx.lineTo(8.5, 10);
                ctx.closePath();
                stroke();
                ctx.beginPath();
                ctx.arc(14.5, 12, 3.2, -0.9, 0.9);
                stroke();
            } else if (n === "folder") {
                ctx.beginPath();
                ctx.moveTo(4.5, 7.5); ctx.lineTo(10, 7.5); ctx.lineTo(11.5, 9.2);
                ctx.lineTo(19.5, 9.2); ctx.lineTo(19.5, 18.5); ctx.lineTo(4.5, 18.5);
                ctx.closePath();
                stroke();
            } else if (n === "info") {
                ctx.beginPath();
                ctx.arc(12, 12, 8.2, 0, Math.PI * 2);
                stroke();
                dot(12, 8.2);
                ctx.beginPath();
                ctx.moveTo(12, 11.2); ctx.lineTo(12, 16.2);
                stroke();
            } else if (n === "dot") {
                dot(12, 12);
            } else {
                ctx.beginPath();
                ctx.arc(12, 12, 8, 0, Math.PI * 2);
                stroke();
            }
            ctx.restore();
        }
    }

    function starPath(ctx, cx, cy, outer, inner) {
        ctx.beginPath();
        for (var i = 0; i < 10; ++i) {
            var radius = (i % 2 === 0) ? outer : inner;
            var angle = -Math.PI / 2 + i * Math.PI / 5;
            var x = cx + Math.cos(angle) * radius;
            var y = cy + Math.sin(angle) * radius;
            if (i === 0)
                ctx.moveTo(x, y);
            else
                ctx.lineTo(x, y);
        }
        ctx.closePath();
    }
}
