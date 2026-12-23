/**
 * Swizzled from @docusaurus/theme-classic DocItem/Layout (Docusaurus 3.10.2)
 * to add a collapsible desktop right-hand table-of-contents ("On this page") rail.
 * The left docs sidebar uses Docusaurus's native `themeConfig.docs.sidebar.hideable`.
 */
import React, {useCallback, useEffect, useRef, useState} from 'react';
import clsx from 'clsx';
import {useWindowSize} from '@docusaurus/theme-common';
import {useDoc} from '@docusaurus/plugin-content-docs/client';
import DocItemPaginator from '@theme/DocItem/Paginator';
import DocVersionBanner from '@theme/DocVersionBanner';
import DocVersionBadge from '@theme/DocVersionBadge';
import DocItemFooter from '@theme/DocItem/Footer';
import DocItemTOCMobile from '@theme/DocItem/TOC/Mobile';
import DocItemTOCDesktop from '@theme/DocItem/TOC/Desktop';
import DocItemContent from '@theme/DocItem/Content';
import DocBreadcrumbs from '@theme/DocBreadcrumbs';
import ContentVisibility from '@theme/ContentVisibility';
import styles from './styles.module.css';

const TOC_STORAGE_KEY = 'aosp-mastery-toc-collapsed';

function readStoredTocCollapsed() {
  try {
    return window.localStorage.getItem(TOC_STORAGE_KEY) === 'true';
  } catch {
    return false;
  }
}

function writeStoredTocCollapsed(collapsed) {
  try {
    window.localStorage.setItem(TOC_STORAGE_KEY, collapsed ? 'true' : 'false');
  } catch {
    // Ignore storage errors (private mode / blocked storage).
  }
}

/**
 * Decide if the toc should be rendered, on mobile or desktop viewports
 */
function useDocTOC() {
  const {frontMatter, toc} = useDoc();
  const windowSize = useWindowSize();
  const hidden = frontMatter.hide_table_of_contents;
  const canRender = !hidden && toc.length > 0;
  const mobile = canRender ? <DocItemTOCMobile /> : undefined;
  const desktop =
    canRender && (windowSize === 'desktop' || windowSize === 'ssr') ? (
      <DocItemTOCDesktop />
    ) : undefined;
  return {
    hidden,
    mobile,
    desktop,
  };
}

function CollapseRightIcon() {
  return (
    <svg width="16" height="16" viewBox="0 0 16 16" aria-hidden="true" fill="none">
      <path
        d="M5.5 3.5L10 8l-4.5 4.5M12 3v10"
        stroke="currentColor"
        strokeWidth="1.5"
        strokeLinecap="round"
        strokeLinejoin="round"
      />
    </svg>
  );
}

function ExpandLeftIcon() {
  return (
    <svg width="16" height="16" viewBox="0 0 16 16" aria-hidden="true" fill="none">
      <path
        d="M10.5 3.5L6 8l4.5 4.5M4 3v10"
        stroke="currentColor"
        strokeWidth="1.5"
        strokeLinecap="round"
        strokeLinejoin="round"
      />
    </svg>
  );
}

export default function DocItemLayout({children}) {
  const docTOC = useDocTOC();
  const {metadata} = useDoc();
  const [tocCollapsed, setTocCollapsed] = useState(false);
  const userToggledRef = useRef(false);
  const collapseBtnRef = useRef(null);
  const expandBtnRef = useRef(null);

  useEffect(() => {
    setTocCollapsed(readStoredTocCollapsed());
  }, []);

  useEffect(() => {
    if (!userToggledRef.current) {
      return;
    }
    userToggledRef.current = false;
    if (tocCollapsed) {
      expandBtnRef.current?.focus();
    } else {
      collapseBtnRef.current?.focus();
    }
  }, [tocCollapsed]);

  const toggleToc = useCallback(() => {
    userToggledRef.current = true;
    setTocCollapsed((prev) => {
      const next = !prev;
      writeStoredTocCollapsed(next);
      return next;
    });
  }, []);

  const showDesktopTocPanel = Boolean(docTOC.desktop) && !tocCollapsed;
  const showTocExpandStrip = Boolean(docTOC.desktop) && tocCollapsed;

  return (
    <div className={clsx('row', styles.docRow)}>
      <div
        className={clsx(
          'col',
          !docTOC.hidden && !tocCollapsed && styles.docItemCol,
          tocCollapsed && styles.docItemColExpanded,
        )}>
        <ContentVisibility metadata={metadata} />
        <DocVersionBanner />
        <div className={styles.docItemContainer}>
          <article>
            <DocBreadcrumbs />
            <DocVersionBadge />
            {docTOC.mobile}
            <DocItemContent>{children}</DocItemContent>
            <DocItemFooter />
          </article>
          <DocItemPaginator />
        </div>
      </div>

      {showDesktopTocPanel && (
        <div className={clsx('col col--3', styles.tocCol)}>
          <aside
            id="aosp-doc-toc-panel"
            className={styles.tocPanel}
            aria-label="Table of contents">
            <div className={styles.tocHeader}>
              <span className={styles.tocTitle}>On this page</span>
              <button
                ref={collapseBtnRef}
                type="button"
                className={styles.tocToggleButton}
                onClick={toggleToc}
                aria-expanded="true"
                aria-controls="aosp-doc-toc-panel"
                aria-label="Hide table of contents"
                title="Hide table of contents">
                <CollapseRightIcon />
              </button>
            </div>
            <div className={styles.tocBody}>{docTOC.desktop}</div>
          </aside>
        </div>
      )}

      {showTocExpandStrip && (
        <div className={styles.tocExpandRail}>
          <button
            ref={expandBtnRef}
            type="button"
            className={styles.tocExpandButton}
            onClick={toggleToc}
            aria-expanded="false"
            aria-label="Show table of contents"
            title="Show table of contents">
            <ExpandLeftIcon />
          </button>
        </div>
      )}
    </div>
  );
}
