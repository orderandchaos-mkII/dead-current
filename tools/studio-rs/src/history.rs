use crate::model::Scene;

#[derive(Clone)]
pub struct HistoryEntry {
    pub id: usize,
    pub label: String,
    pub icon: String,
    pub snapshot: String, // compact JSON snapshot for zero-divergence exact undo/redo
}

pub struct CommandHistory {
    pub entries: Vec<HistoryEntry>,
    pub cursor: usize,
    pub max_steps: usize,
    next_id: usize,
}

impl CommandHistory {
    pub fn new(initial: &Scene, label: &str) -> Self {
        let snap = serde_json::to_string(initial).unwrap_or_default();
        Self {
            entries: vec![HistoryEntry {
                id: 1,
                label: label.to_string(),
                icon: "◉".to_string(),
                snapshot: snap,
            }],
            cursor: 0,
            max_steps: 100,
            next_id: 2,
        }
    }

    pub fn commit(&mut self, scene: &Scene, label: &str, icon: &str) -> bool {
        let snap = serde_json::to_string(scene).unwrap_or_default();
        if self.entries.get(self.cursor).map(|e| e.snapshot == snap).unwrap_or(false) {
            return false;
        }
        self.entries.truncate(self.cursor + 1);
        self.entries.push(HistoryEntry {
            id: self.next_id,
            label: label.to_string(),
            icon: icon.to_string(),
            snapshot: snap,
        });
        self.next_id += 1;
        if self.entries.len() > self.max_steps {
            let excess = self.entries.len() - self.max_steps;
            self.entries.drain(0..excess);
        }
        self.cursor = self.entries.len() - 1;
        true
    }

    pub fn can_undo(&self) -> bool {
        self.cursor > 0
    }

    pub fn can_redo(&self) -> bool {
        self.cursor + 1 < self.entries.len()
    }

    pub fn undo(&mut self) -> Option<Scene> {
        if !self.can_undo() {
            return None;
        }
        self.cursor -= 1;
        serde_json::from_str(&self.entries[self.cursor].snapshot).ok()
    }

    pub fn redo(&mut self) -> Option<Scene> {
        if !self.can_redo() {
            return None;
        }
        self.cursor += 1;
        serde_json::from_str(&self.entries[self.cursor].snapshot).ok()
    }

    pub fn jump(&mut self, idx: usize) -> Option<Scene> {
        if idx >= self.entries.len() || idx == self.cursor {
            return None;
        }
        self.cursor = idx;
        serde_json::from_str(&self.entries[self.cursor].snapshot).ok()
    }
}
