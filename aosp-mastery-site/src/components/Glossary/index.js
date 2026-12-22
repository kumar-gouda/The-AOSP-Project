import React, {useMemo, useState, useEffect, useCallback} from 'react';
import clsx from 'clsx';
import {GLOSSARY} from '../../../data/glossary-terms.mjs';
import styles from './styles.module.css';

/**
 * Searchable AOSP/Android/kernel glossary with interactive Flashcard / Active Recall mode,
 * and a Plain-English / Everyday Analogy toggle designed for non-native English speakers.
 */


// Sort alphabetically by default
const DEFAULT_SORTED = [...GLOSSARY].sort((a, b) => a.term.localeCompare(b.term));
const CATEGORIES = [...new Set(GLOSSARY.map((g) => g.category))].sort();

export default function Glossary() {
  const [mode, setMode] = useState('list'); // 'list' or 'flashcard'
  const [styleMode, setStyleMode] = useState('technical'); // 'technical' or 'simple'
  const [filter, setFilter] = useState('');
  const [category, setCategory] = useState('all');

  // Flashcard specific state
  const [cardIndex, setCardIndex] = useState(0);
  const [isFlipped, setIsFlipped] = useState(false);
  const [deck, setDeck] = useState(DEFAULT_SORTED);
  const [mastered, setMastered] = useState({});

  // Reset flashcard state when category changes
  useEffect(() => {
    let list = DEFAULT_SORTED;
    if (category !== 'all') {
      list = list.filter((g) => g.category === category);
    }
    setDeck(list);
    setCardIndex(0);
    setIsFlipped(false);
  }, [category]);

  const filteredList = useMemo(() => {
    let list = DEFAULT_SORTED;
    if (category !== 'all') {
      list = list.filter((g) => g.category === category);
    }
    if (filter) {
      const lower = filter.toLowerCase();
      list = list.filter(
        (g) =>
          g.term.toLowerCase().includes(lower) ||
          g.full.toLowerCase().includes(lower) ||
          g.def.toLowerCase().includes(lower) ||
          (g.simpleDef && g.simpleDef.toLowerCase().includes(lower)),
      );
    }
    return list;
  }, [filter, category]);

  const currentCard = deck[cardIndex] || null;

  const handleShuffle = useCallback(() => {
    const shuffled = [...deck];
    for (let i = shuffled.length - 1; i > 0; i -= 1) {
      const j = Math.floor(Math.random() * (i + 1));
      [shuffled[i], shuffled[j]] = [shuffled[j], shuffled[i]];
    }
    setDeck(shuffled);
    setCardIndex(0);
    setIsFlipped(false);
  }, [deck]);

  const handleNextCard = useCallback(() => {
    setIsFlipped(false);
    setCardIndex((prev) => (prev + 1) % deck.length);
  }, [deck.length]);

  const handlePrevCard = useCallback(() => {
    setIsFlipped(false);
    setCardIndex((prev) => (prev - 1 + deck.length) % deck.length);
  }, [deck.length]);

  const handleMarkMastered = useCallback((term, status) => {
    setMastered((prev) => ({...prev, [term]: status}));
    handleNextCard();
  }, [handleNextCard]);

  // Keyboard navigation for flashcard mode
  useEffect(() => {
    if (mode !== 'flashcard') return;

    const handleKeyDown = (e) => {
      const tag = e.target?.tagName;
      if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT' || tag === 'BUTTON') return;
      if (e.code === 'Space') {
        e.preventDefault();
        setIsFlipped((f) => !f);
      } else if (e.code === 'ArrowRight') {
        e.preventDefault();
        handleNextCard();
      } else if (e.code === 'ArrowLeft') {
        e.preventDefault();
        handlePrevCard();
      }
    };

    window.addEventListener('keydown', handleKeyDown);
    return () => window.removeEventListener('keydown', handleKeyDown);
  }, [mode, handleNextCard, handlePrevCard]);

  const masteredCount = deck.filter((g) => mastered[g.term] === 'known').length;

  return (
    <div className={styles.glossary}>
      {/* Mode Switcher Tabs */}
      <div className={styles.modeTabs}>
        <button
          type="button"
          aria-pressed={mode === 'list'}
          className={clsx(
            styles.modeButton,
            mode === 'list' && styles.modeButtonActive,
          )}
          onClick={() => setMode('list')}>
          📚 Browse Glossary
        </button>
        <button
          type="button"
          aria-pressed={mode === 'flashcard'}
          className={clsx(
            styles.modeButton,
            mode === 'flashcard' && styles.modeButtonActive,
          )}
          onClick={() => setMode('flashcard')}>
          ⚡ Flashcards & Active Recall
        </button>

        {/* Language Style Switcher */}
        <div style={{marginLeft: 'auto', display: 'flex', gap: '0.35rem'}}>
          <button
            type="button"
            aria-pressed={styleMode === 'technical'}
            className={clsx(
              'button button--sm',
              styleMode === 'technical' ? 'button--primary' : 'button--secondary',
            )}
            onClick={() => setStyleMode('technical')}
            title="Technical AOSP engineering definitions">
            📖 Technical View
          </button>
          <button
            type="button"
            aria-pressed={styleMode === 'simple'}
            className={clsx(
              'button button--sm',
              styleMode === 'simple' ? 'button--primary' : 'button--secondary',
            )}
            onClick={() => setStyleMode('simple')}
            title="Clean, plain English definitions and real-world analogies">
            💡 Plain English &amp; Analogies
          </button>
        </div>
      </div>

      {/* Category filter bar */}
      <div className={styles.controls}>
        <div className={styles.filters}>
          <button
            type="button"
            aria-pressed={category === 'all'}
            className={clsx(
              'button button--sm',
              category === 'all' ? 'button--primary' : 'button--secondary',
            )}
            onClick={() => setCategory('all')}>
            All ({GLOSSARY.length})
          </button>
          {CATEGORIES.map((cat) => {
            const count = GLOSSARY.filter((g) => g.category === cat).length;
            return (
              <button
                key={cat}
                type="button"
                aria-pressed={category === cat}
                className={clsx(
                  'button button--sm',
                  category === cat ? 'button--primary' : 'button--secondary',
                )}
                onClick={() => setCategory(cat)}>
                {cat} ({count})
              </button>
            );
          })}
        </div>
      </div>

      {mode === 'list' ? (
        <>
          <div className={styles.searchRow}>
            <input
              type="text"
              placeholder="Search terms, acronyms, or descriptions..."
              value={filter}
              onChange={(e) => setFilter(e.target.value)}
              className={styles.search}
              aria-label="Search glossary terms"
            />
            <p className={styles.count}>
              Showing <strong>{filteredList.length}</strong> of {GLOSSARY.length} terms
            </p>
          </div>

          <dl className={styles.list}>
            {filteredList.map((g) => (
              <div key={g.term} className={styles.entry}>
                <dt className={styles.term}>
                  <code>{g.term}</code>
                  <span className={styles.full}>{g.full}</span>
                  <span className={styles.category}>{g.category}</span>
                </dt>
                {styleMode === 'simple' ? (
                  <dd className={styles.def}>
                    <p style={{margin: '0 0 0.35rem', fontWeight: 500}}>
                      {g.simpleDef || g.def}
                    </p>
                    {g.analogy && (
                      <p style={{margin: 0, fontStyle: 'italic', color: 'var(--ifm-color-emphasis-700)', fontSize: '0.88rem'}}>
                        <strong>💡 Everyday Analogy:</strong> {g.analogy}
                      </p>
                    )}
                  </dd>
                ) : (
                  <dd className={styles.def}>{g.def}</dd>
                )}
              </div>
            ))}
          </dl>
          {filteredList.length === 0 && (
            <p className={styles.empty}>No terms match your search filter.</p>
          )}
        </>
      ) : (
        <div className={styles.flashcardSection}>
          <div className={styles.flashcardHeader}>
            <span className={styles.deckStats}>
              Card <strong>{cardIndex + 1}</strong> of <strong>{deck.length}</strong>
              {' '}&bull; Mastered: <strong>{masteredCount}</strong>
            </span>
            <div className={styles.deckActions}>
              <button
                type="button"
                className="button button--sm button--secondary"
                onClick={handleShuffle}>
                🔀 Shuffle
              </button>
              <button
                type="button"
                className="button button--sm button--secondary"
                onClick={() => {
                  setMastered({});
                  setCardIndex(0);
                  setIsFlipped(false);
                }}>
                ↺ Reset Progress
              </button>
            </div>
          </div>

          {currentCard ? (
            <div
              className={clsx(styles.cardContainer, isFlipped && styles.cardFlipped)}
              onClick={() => setIsFlipped((f) => !f)}
              role="button"
              tabIndex={0}
              aria-pressed={isFlipped}
              aria-label={`Flashcard for ${currentCard.term}. ${isFlipped ? 'Showing definition' : 'Activate to reveal definition'}.`}
              onKeyDown={(e) => {
                if (e.key === 'Enter' || e.key === ' ') {
                  e.preventDefault();
                  setIsFlipped((f) => !f);
                }
              }}>
              <div className={styles.cardInner}>
                {/* Front of card */}
                <div className={styles.cardFront}>
                  <div className={styles.cardBadge}>{currentCard.category}</div>
                  <div className={styles.cardTerm}>{currentCard.term}</div>
                  <div className={styles.cardHint}>Tap card or press [Space] to reveal definition</div>
                </div>

                {/* Back of card */}
                <div className={styles.cardBack}>
                  <div className={styles.cardBadge}>{currentCard.category}</div>
                  <div className={styles.cardTermSmall}>{currentCard.term}</div>
                  <div className={styles.cardFullName}>{currentCard.full}</div>
                  {styleMode === 'simple' ? (
                    <div>
                      <p className={styles.cardDefinition} style={{marginBottom: '0.5rem'}}>
                        {currentCard.simpleDef || currentCard.def}
                      </p>
                      {currentCard.analogy && (
                        <p style={{fontSize: '0.85rem', color: 'var(--ifm-color-emphasis-700)', fontStyle: 'italic', margin: 0}}>
                          <strong>💡 Analogy:</strong> {currentCard.analogy}
                        </p>
                      )}
                    </div>
                  ) : (
                    <div className={styles.cardDefinition}>{currentCard.def}</div>
                  )}
                </div>
              </div>
            </div>
          ) : (
            <p className={styles.empty}>No cards in this category.</p>
          )}

          {/* Flashcard Controls */}
          {currentCard && (
            <div className={styles.cardControls}>
              <button
                type="button"
                className="button button--secondary"
                onClick={handlePrevCard}
                disabled={deck.length <= 1}>
                &larr; Prev
              </button>
              <button
                type="button"
                className={clsx('button', isFlipped ? 'button--warning' : 'button--primary')}
                onClick={() => setIsFlipped((f) => !f)}>
                {isFlipped ? 'Hide Answer' : 'Reveal Answer'}
              </button>
              {isFlipped && (
                <>
                  <button
                    type="button"
                    className="button button--danger"
                    onClick={() => handleMarkMastered(currentCard.term, 'review')}>
                    Need Review
                  </button>
                  <button
                    type="button"
                    className="button button--success"
                    onClick={() => handleMarkMastered(currentCard.term, 'known')}>
                    ✓ I Know This!
                  </button>
                </>
              )}
              <button
                type="button"
                className="button button--secondary"
                onClick={handleNextCard}
                disabled={deck.length <= 1}>
                Next &rarr;
              </button>
            </div>
          )}
          <p className={styles.hotkeyHint}>
            Keyboard Shortcuts: <code>Space</code> to flip, <code>&larr;</code> / <code>&rarr;</code> for prev/next card.
          </p>
        </div>
      )}
    </div>
  );
}
