import os, re

os.chdir(os.path.dirname(os.path.abspath(__file__)))
qrc = open("resources.qrc", encoding="utf-8").read()
icons, thumbs = qrc.split('<qresource prefix="/thumbs">')

lines = re.findall(r"[ \t]*<file>StratagemIcons/.*?</file>\n", icons)
for line in lines:
    icons = icons.replace(line, "")
thumbs = thumbs.replace("</qresource>", "".join(lines) + "    </qresource>", 1)

open("resources.qrc", "w", encoding="utf-8").write(icons + '<qresource prefix="/thumbs">' + thumbs)
print("Moved", len(lines))