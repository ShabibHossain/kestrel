import QtQuick

/*
 * Mounts the active engine page's render item.
 *
 * The item is created and owned by the engine adapter. This host only gives it
 * a visual parent and a size, and asks the adapter to release it before the
 * tab changes or the window goes away.
 */
Item {
    id: host

    property var tab: null
    property var mountedTab: null
    property var mountedItem: null
    clip: true

    onTabChanged: mount()
    onWidthChanged: resize()
    onHeightChanged: resize()

    Component.onDestruction: unmount()

    function mount() {
        if (mountedTab === tab && mountedItem)
            return;
        unmount();
        if (!tab)
            return;
        var item = tab.view;
        if (!item)
            return;
        mountedTab = tab;
        mountedItem = item;
        item.parent = host;
        item.x = 0;
        item.y = 0;
        item.width = host.width;
        item.height = host.height;
        item.visible = true;
    }

    function resize() {
        if (!mountedItem)
            return;
        mountedItem.width = host.width;
        mountedItem.height = host.height;
    }

    function unmount() {
        if (!mountedItem)
            return;
        var owner = mountedTab;
        mountedItem = null;
        mountedTab = null;
        if (owner && owner.detachView)
            owner.detachView();
    }
}
