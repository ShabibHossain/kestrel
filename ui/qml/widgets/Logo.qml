import QtQuick

/*
 * Kestrel mark: a simplified bird wing built from the accent color. Drawn at
 * runtime so it inherits the active theme.
 */
Item {
    id: root

    property color color: Theme.tokens.accent
    property real size: 20

    implicitWidth: size
    implicitHeight: size

    Canvas {
        id: canvas
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d");
            ctx.reset();
            ctx.clearRect(0, 0, canvas.width, canvas.height);
            var s = Math.min(canvas.width, canvas.height) / 24;
            ctx.save();
            ctx.scale(s, s);
            ctx.fillStyle = root.color;
            ctx.strokeStyle = root.color;
            ctx.lineWidth = 1.5;
            ctx.lineJoin = "round";
            ctx.lineCap = "round";

            // Wing silhouette.
            ctx.beginPath();
            ctx.moveTo(4.2, 13.8);
            ctx.quadraticCurveTo(10.5, 12.4, 14.4, 5.2);
            ctx.quadraticCurveTo(17.2, 11.2, 10.0, 16.8);
            ctx.quadraticCurveTo(14.4, 16.1, 18.6, 12.4);
            ctx.quadraticCurveTo(17.1, 18.4, 9.4, 19.6);
            ctx.quadraticCurveTo(5.3, 18.4, 4.2, 13.8);
            ctx.closePath();
            ctx.fill();

            // Tail feather.
            ctx.beginPath();
            ctx.moveTo(8.2, 18.9);
            ctx.lineTo(6.4, 21.2);
            ctx.lineTo(10.4, 20.3);
            ctx.closePath();
            ctx.fill();
            ctx.restore();
        }
    }

    onColorChanged: canvas.requestPaint()
    onSizeChanged: canvas.requestPaint()
    onWidthChanged: canvas.requestPaint()
    onHeightChanged: canvas.requestPaint()
}
