#!/bin/bash

# Get the directory containing the script
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# Input and output paths
SIGNAL_XML_PATH="$PROJECT_ROOT/src/dbus/xml/DeviceManager_DBus_Signal.xml"
METHOD_XML_PATH="$PROJECT_ROOT/src/dbus/xml/DeviceManager_DBus_Method.xml"
SIGNAL_DOC_PATH="$PROJECT_ROOT/docs/dbus/signals.md"
METHOD_DOC_PATH="$PROJECT_ROOT/docs/dbus/methods.md"

# Run the Python script
python3 "$SCRIPT_DIR/generate_dbus_docs/generate_dbus_docs.py" "$SIGNAL_XML_PATH" "$SIGNAL_DOC_PATH"
python3 "$SCRIPT_DIR/generate_dbus_docs/generate_dbus_docs.py" "$METHOD_XML_PATH" "$METHOD_DOC_PATH"

# Check if the documentation was modified
if git diff --quiet "$SIGNAL_DOC_PATH" "$METHOD_DOC_PATH"; then
    echo "No changes in documentation."
else
    echo "Documentation updated. Please review the changes in $SIGNAL_DOC_PATH and $METHOD_DOC_PATH"
fi 