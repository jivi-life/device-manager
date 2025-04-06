#!/usr/bin/env python3

import xml.etree.ElementTree as ET
import os
import sys
from datetime import datetime

def get_comment(element):
    """Extract comment from element if present"""
    comment = element.find("comment")
    if comment is not None:
        return comment.text.strip()
    return None

def generate_arg_doc(arg):
    """Generate documentation for a single argument"""
    arg_name = arg.get('name')
    arg_type = get_dbus_type_description(arg.get('type'))
    direction = arg.get('direction', '')
    
    # 화살표 추가 (direction이 있는 경우에만)
    direction_arrow = ''
    if direction == 'in':
        direction_arrow = ' <span style="color:green">←</span> '  # 초록색 왼쪽 화살표
    elif direction == 'out':
        direction_arrow = ' <span style="color:red">→</span> '  # 빨간색 오른쪽 화살표
    
    doc = f"- `{arg_name}`{direction_arrow}({arg_type})\n"
    
    # Add argument comment if present
    arg_comment = get_comment(arg)
    if arg_comment:
        doc += f"  - {arg_comment}\n"
    return doc

def generate_signal_doc(signal):
    """Generate markdown documentation for a single signal"""
    name = signal.get('name')
    doc = f"### {name}\n\n"
    
    # Add comment/description if available
    comment = get_comment(signal)
    if comment:
        doc += f"{comment}\n\n"
    
    # Document arguments
    args = signal.findall('arg')
    if args:
        doc += "**Arguments:**\n"
        for arg in args:
            doc += generate_arg_doc(arg)
    doc += "\n"
    return doc

def generate_method_doc(method):
    """Generate markdown documentation for a single method"""
    name = method.get('name')
    doc = f"### {name}\n\n"
    
    # Add comment/description if available
    comment = get_comment(method)
    if comment:
        doc += f"{comment}\n\n"
    
    # Document arguments
    in_args = method.findall('arg[@direction="in"]')
    out_args = method.findall('arg[@direction="out"]')
    
    if in_args:
        doc += "**Input Arguments:**\n"
        for arg in in_args:
            doc += generate_arg_doc(arg)
        doc += "\n"
    
    if out_args:
        doc += "**Output Arguments:**\n"
        for arg in out_args:
            doc += generate_arg_doc(arg)
        doc += "\n"
    
    return doc

def get_dbus_type_description(dbus_type):
    """Convert D-Bus type codes to human-readable descriptions"""
    types = {
        's': 'string',
        'i': 'integer',
        'b': 'boolean',
        'u': 'unsigned integer',
        'd': 'double',
        'y': 'byte',
        'n': 'int16',
        'q': 'uint16',
        'x': 'int64',
        't': 'uint64',
        'a': 'array',
        'v': 'variant',
        'a{ss}': 'dictionary of strings',
    }
    return types.get(dbus_type, dbus_type)

def generate_docs(xml_path):
    """Generate markdown documentation from D-Bus XML file"""
    tree = ET.parse(xml_path)
    root = tree.getroot()
    
    # 파일명에 따라 제목 결정
    doc_type = "Signals" if "Signal" in xml_path else "Methods"
    
    doc = f"""# DeviceManager D-Bus {doc_type}

> Auto-generated from {os.path.basename(xml_path)} on {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}

This document describes the D-Bus {doc_type.lower()} exposed by the DeviceManager service.

"""
    
    for interface in root.findall('interface'):
        interface_name = interface.get('name')
        doc += f"## Interface: `{interface_name}`\n\n"
        
        if doc_type == "Signals":
            signals = interface.findall('signal')
            if signals:
                for signal in signals:
                    doc += generate_signal_doc(signal)
        else:
            methods = interface.findall('method')
            if methods:
                for method in methods:
                    doc += generate_method_doc(method)
    
    return doc

def main():
    if len(sys.argv) != 3:
        print("Usage: generate_dbus_docs.py <xml_file> <output_markdown>")
        sys.exit(1)
    
    xml_path = sys.argv[1]
    output_path = sys.argv[2]
    
    if not os.path.exists(xml_path):
        print(f"Error: XML file not found: {xml_path}")
        sys.exit(1)
    
    # Generate documentation
    doc = generate_docs(xml_path)
    
    # Ensure output directory exists
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    
    # Write documentation
    with open(output_path, 'w') as f:
        f.write(doc)
    
    print(f"Documentation generated: {output_path}")

if __name__ == "__main__":
    main()