# A stand-in for the Maliit input method server, for testing the game's on-screen keyboard client on
# a desktop. It listens on a private D-Bus socket like the real server, logs what the game asks for,
# and "types" what a control file tells it to.
#
# usage: fake_maliit.py <socket path> <control file> <log file> <window width> <window height> [keyboard height]
# start the game with MALIIT_SERVER_ADDRESS=unix:path=<socket path>
#
# control file, one command per line (lines are picked up as they are appended):
#   commit <text>      the keyboard commits text (use \n for Enter inside the text)
#   preedit <text>     the keyboard shows text it is still composing
#   key backspace|return
#   closed             the player closes the keyboard (the server hides it on its own)
#   lost               another application takes the input method
#   quit
import os
import sys
import time

import dbus
import dbus.connection
import dbus.mainloop.glib
import dbus.server
import dbus.service
from gi.repository import GLib

dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)

socket_path, control_path, log_path = sys.argv[1], sys.argv[2], sys.argv[3]
win_w, win_h = int(sys.argv[4]), int(sys.argv[5])
kb_h = int(sys.argv[6]) if len(sys.argv) > 6 else int(win_h * 0.49)

log_file = open(log_path, 'w')
t0 = time.time()


def log(*parts):
    log_file.write('%7.2f %s\n' % (time.time() - t0, ' '.join(str(p) for p in parts)))
    log_file.flush()


SERVER_IF = 'com.meego.inputmethod.uiserver1'
CONTEXT_IF = 'com.meego.inputmethod.inputcontext1'
QT_KEY_PRESS, QT_KEY_RELEASE = 6, 7
QT_KEYS = {'backspace': 0x01000003, 'return': 0x01000004}

clients = []


def ignore(*_args):
    pass


def failed(error):
    log('CALL FAILED', error)


class UiServer(dbus.service.Object):
    def __init__(self, conn):
        dbus.service.Object.__init__(self, conn, '/com/meego/inputmethod/uiserver1')
        self.conn = conn
        self.context = dbus.Interface(
            conn.get_object(None, '/com/meego/inputmethod/inputcontext', introspect=False), CONTEXT_IF)
        self.shown = False

    def call(self, name, *args):
        getattr(self.context, name)(*args, reply_handler=ignore, error_handler=failed)

    def area(self, height):
        if height > 0:
            self.call('updateInputMethodArea', dbus.Int32(0), dbus.Int32(win_h - height), dbus.Int32(win_w), dbus.Int32(height))
        else:
            self.call('updateInputMethodArea', dbus.Int32(0), dbus.Int32(0), dbus.Int32(0), dbus.Int32(0))

    @dbus.service.method(SERVER_IF, in_signature='', out_signature='')
    def activateContext(self):
        log('activateContext')

    @dbus.service.method(SERVER_IF, in_signature='', out_signature='')
    def showInputMethod(self):
        log('showInputMethod')
        self.shown = True
        # the real keyboard slides up and reports its area on the way
        GLib.timeout_add(60, lambda: self.area(kb_h // 2) and False)
        GLib.timeout_add(140, lambda: self.area(kb_h) and False)

    @dbus.service.method(SERVER_IF, in_signature='', out_signature='')
    def hideInputMethod(self):
        log('hideInputMethod')
        self.shown = False
        GLib.timeout_add(60, lambda: self.area(kb_h // 2) and False)
        GLib.timeout_add(140, lambda: self.area(0) and False)

    @dbus.service.method(SERVER_IF, in_signature='', out_signature='')
    def reset(self):
        log('reset')

    @dbus.service.method(SERVER_IF, in_signature='a{sv}b', out_signature='')
    def updateWidgetInformation(self, info, focus_changed):
        focus = bool(info.get('focusState', False))
        text = info.get('surroundingText')
        log('updateWidgetInformation focus=%d changed=%d%s%s' % (
            focus, bool(focus_changed),
            '' if text is None else ' text=%r cursor=%d' % (str(text), int(info.get('cursorPosition', -1))),
            '' if 'contentType' not in info else ' type=%d hidden=%d' % (int(info['contentType']), bool(info.get('hiddenText', False)))))


class Server(dbus.server.Server):
    def connection_added(self, conn):
        log('client connected')
        clients.append(UiServer(conn))

    def connection_removed(self, conn):
        log('client disconnected')
        clients[:] = [c for c in clients if c.conn is not conn]


if os.path.exists(socket_path):
    os.unlink(socket_path)
server = Server('unix:path=' + socket_path)
log('listening at', server.address, 'window %dx%d keyboard height %d' % (win_w, win_h, kb_h))

loop = GLib.MainLoop()
control_pos = 0


def run_command(line):
    line = line.rstrip('\n')
    if not line or line.startswith('#'):
        return
    log('command:', line)
    command, _, arg = line.partition(' ')
    if command == 'quit':
        loop.quit()
        return
    for client in clients:
        if command == 'commit':
            client.call('commitString', dbus.String(arg.replace('\\n', '\n')), dbus.Int32(0), dbus.Int32(0), dbus.Int32(-1))
        elif command == 'preedit':
            formats = dbus.Array([], signature='(iii)')
            client.call('updatePreedit', dbus.String(arg), formats, dbus.Int32(0), dbus.Int32(0), dbus.Int32(-1))
        elif command == 'key':
            code = QT_KEYS[arg]
            for kind in (QT_KEY_PRESS, QT_KEY_RELEASE):
                client.call('keyEvent', dbus.Int32(kind), dbus.Int32(code), dbus.Int32(0), dbus.String(''),
                            dbus.Boolean(False), dbus.Int32(1), dbus.Byte(0))
        elif command == 'closed':
            client.shown = False
            client.call('imInitiatedHide')
            client.area(0)
        elif command == 'lost':
            client.shown = False
            client.call('activationLostEvent')
            client.area(0)


def poll_control():
    global control_pos
    try:
        with open(control_path, 'r', encoding='utf-8') as f:
            f.seek(control_pos)
            data = f.read()
    except OSError:
        return True
    # only whole lines
    end = data.rfind('\n')
    if end >= 0:
        for line in data[:end].split('\n'):
            run_command(line)
        control_pos += len(data[:end + 1].encode('utf-8'))
    return True


GLib.timeout_add(100, poll_control)
loop.run()
log('quit')
