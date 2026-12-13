class TrieNode {
  constructor() {
    this.children = new Map();
    this.isEndOfWord = false;
  }
}

class Trie {
  constructor() {
    this.root = new TrieNode();
  }

  insert(text) {
    let current = this.root;

    for (const character of text) {
      if (!current.children.has(character)) {
        current.children.set(character, new TrieNode());
      }

      current = current.children.get(character);
    }

    current.isEndOfWord = true;
  }

  search(text) {
    let current = this.root;

    for (const character of text) {
      if (!current.children.has(character)) {
        return false;
      }

      current = current.children.get(character);
    }

    return current.isEndOfWord;
  }

  startsWith(prefix) {
    let current = this.root;

    for (const character of prefix) {
      if (!current.children.has(character)) {
        return false;
      }

      current = current.children.get(character);
    }

    return true;
  }
}

module.exports = Trie;
