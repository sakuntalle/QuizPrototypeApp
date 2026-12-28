import QtQuick

// Text that wraps, and that screen readers can read.
Text {
    textFormat: Text.PlainText
    color: Theme.text
    wrapMode: Text.Wrap

    Accessible.role: Accessible.StaticText
    Accessible.name: text
}
