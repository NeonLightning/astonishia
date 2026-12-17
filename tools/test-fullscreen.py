"""Handle X11 fullscreen requests on the disposable Xvfb test display."""
from Xlib import X, Xatom, display

d = display.Display()
root = d.screen().root
root.change_attributes(event_mask=X.SubstructureRedirectMask | X.SubstructureNotifyMask)
state = d.intern_atom('_NET_WM_STATE')
full = d.intern_atom('_NET_WM_STATE_FULLSCREEN')
root.change_property(d.intern_atom('_NET_SUPPORTED'), Xatom.ATOM, 32, [state, full])
wm = root.create_window(0, 0, 1, 1, 0, X.CopyFromParent)
check = d.intern_atom("_NET_SUPPORTING_WM_CHECK")
for window in (root, wm):
    window.change_property(check, Xatom.WINDOW, 32, [wm.id])
wm.change_property(d.intern_atom("_NET_WM_NAME"), d.intern_atom("UTF8_STRING"), 8, b"Test WM")
saved = {}
d.sync()
print('ready', flush=True)
while True:
    e = d.next_event()
    if e.type == X.ClientMessage: print(d.get_atom_name(e.client_type), e.data, flush=True)
    if e.type == X.MapRequest:
        e.window.map()
    elif e.type == X.ConfigureRequest:
        fields = ('x','y','width','height','border_width','sibling','stack_mode')
        e.window.configure(**{key: getattr(e, key) for i,key in enumerate(fields)
                              if e.value_mask & (1 << i)})
    elif e.type == X.ClientMessage and e.client_type == state and full in e.data[1][1:3]:
        w = e.window
        action = e.data[1][0]
        print('fullscreen', action, flush=True)
        if action == 1 or (action == 2 and w.id not in saved):
            saved.setdefault(w.id, w.get_geometry())
            w.change_property(state, Xatom.ATOM, 32, [full])
            w.configure(x=0, y=0, width=d.screen().width_in_pixels, height=d.screen().height_in_pixels)
        elif w.id in saved:
            g = saved.pop(w.id)
            w.change_property(state, Xatom.ATOM, 32, [])
            w.configure(x=g.x, y=g.y, width=g.width, height=g.height)
