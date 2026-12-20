// Chain-of-Command Undo / Redo History Engine for Dead Current World Studio
// Supports:
//  - Named chronological command chain (up to 100 entries) with automatic no-op deduplication
//  - Interactive drag/slider transactions: begin(label, icon) -> live edits -> commitPending(scene, sel)
//    (merely clicking without changing the scene pushes ZERO ghost history entries!)
//  - Direct time-travel jumpTo(index), step undo() / redo(), and selection restoration!

const cloneSelection = (sel) => (sel ? JSON.parse(JSON.stringify(sel)) : null)

export class CommandHistory {
  constructor(initialScene, initialLabel = 'Initial State', maxEntries = 100) {
    this.maxEntries = maxEntries
    this.entries = []
    this.index = -1
    this.pending = null
    this.nextId = 1
    this.listeners = new Set()
    this.reset(initialScene, initialLabel, null)
  }

  onChange(fn) {
    this.listeners.add(fn)
    return () => this.listeners.delete(fn)
  }

  _emit() {
    for (const fn of this.listeners) fn(this)
  }

  reset(scene, label = 'Initial State', selection = null) {
    this.pending = null
    this.entries = [{
      id: this.nextId++,
      label,
      icon: '🗺',
      time: Date.now(),
      snapshot: JSON.stringify(scene),
      selection: cloneSelection(selection)
    }]
    this.index = 0
    this._emit()
  }

  // Start a continuous edit transaction (drag, brush stroke, slider scrub).
  // Nothing is pushed until commitPending() confirms the scene actually changed!
  begin(label, icon = '✎') {
    this.pending = { label: label || 'Edit', icon, startedAt: Date.now() }
  }

  // Finalize a pending transaction only if the scene differs from the active snapshot.
  commitPending(scene, selection = null, overrideLabel = null) {
    if (!this.pending) return false
    const { label, icon } = this.pending
    this.pending = null
    return this.commit(overrideLabel || label, icon, scene, selection)
  }

  cancelPending() {
    this.pending = null
  }

  // Commit an atomic command snapshot (auto-skips identical no-op states).
  commit(label, icon = '✎', scene, selection = null) {
    const snap = JSON.stringify(scene)
    const cur = this.entries[this.index]
    if (cur && cur.snapshot === snap) {
      return false // No actual change — never pollute undo chain with ghost entries!
    }
    // Truncate any undone future branch when a new command branches off
    if (this.index < this.entries.length - 1) {
      this.entries.length = this.index + 1
    }
    this.entries.push({
      id: this.nextId++,
      label: label || 'Edit',
      icon: icon || '✎',
      time: Date.now(),
      snapshot: snap,
      selection: cloneSelection(selection)
    })
    if (this.entries.length > this.maxEntries) {
      this.entries.shift()
    }
    this.index = this.entries.length - 1
    this._emit()
    return true
  }

  canUndo() { return this.index > 0 }
  canRedo() { return this.index < this.entries.length - 1 }

  currentEntry() { return this.entries[this.index] || null }
  undoLabel() { return this.canUndo() ? this.entries[this.index].label : null }
  redoLabel() { return this.canRedo() ? this.entries[this.index + 1].label : null }

  undo() {
    this.pending = null
    if (!this.canUndo()) return null
    const undoneLabel = this.entries[this.index].label
    this.index--
    const target = this.entries[this.index]
    this._emit()
    return {
      scene: JSON.parse(target.snapshot),
      selection: cloneSelection(target.selection),
      entry: target,
      undoneLabel
    }
  }

  redo() {
    this.pending = null
    if (!this.canRedo()) return null
    this.index++
    const target = this.entries[this.index]
    this._emit()
    return {
      scene: JSON.parse(target.snapshot),
      selection: cloneSelection(target.selection),
      entry: target
    }
  }

  jumpTo(targetIdx) {
    this.pending = null
    const idx = Math.max(0, Math.min(this.entries.length - 1, targetIdx))
    if (idx === this.index) return null
    this.index = idx
    const target = this.entries[this.index]
    this._emit()
    return {
      scene: JSON.parse(target.snapshot),
      selection: cloneSelection(target.selection),
      entry: target
    }
  }

  // Collapse history to the current state only (keeps current edits intact)
  clearToCurrent() {
    this.pending = null
    const cur = this.entries[this.index]
    if (!cur) return
    this.entries = [{ ...cur, id: this.nextId++, label: 'Checkpoint', icon: '⚑', time: Date.now() }]
    this.index = 0
    this._emit()
  }
}
