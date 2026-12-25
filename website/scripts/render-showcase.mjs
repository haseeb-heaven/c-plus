#!/usr/bin/env node
/*
 * Regenerate the #showcase section of website/index.html from
 * website/showcase.projects.json.
 *
 *   node website/scripts/render-showcase.mjs          # rewrite the cards and count
 *   node website/scripts/render-showcase.mjs --check  # exit 1 if index.html is stale
 *
 * Only projects with "production": true are rendered. Flip a project's flag in
 * the manifest once it ships a README, passing tests, screenshots and a release
 * binary; the heading count is derived from the same list.
 */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const websiteDir = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
export const manifestPath = path.join(websiteDir, 'showcase.projects.json');
export const indexPath = path.join(websiteDir, 'index.html');

const REPO_URL = 'https://github.com/haseeb-heaven/awesome-c-plus';
const BROWSER_PLAY_URL = 'https://haseeb-heaven.github.io/awesome-c-plus/?app=';
const RELEASE_TAG = 'v1.0.0';

export const MARKERS = {
  countStart: '<!-- showcase:count:start -->',
  countEnd: '<!-- showcase:count:end -->',
  cardsStart: '<!-- showcase:cards:start -->',
  cardsEnd: '<!-- showcase:cards:end -->'
};

function escapeHtml(value) {
  return String(value)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;');
}

export function loadManifest(file = manifestPath) {
  return JSON.parse(fs.readFileSync(file, 'utf8'));
}

export function productionProjects(manifest) {
  return manifest.projects.filter((project) => project.production === true);
}

function renderCard(project, index) {
  const delay = [0, 80, 160][index % 3];
  const readmeUrl = `${REPO_URL}/blob/develop/${project.folder}/README.md`;
  const actions = [];
  if (project.browserApp) {
    actions.push(
      `              <a class="btn btn-primary btn-sm" href="${BROWSER_PLAY_URL}${escapeHtml(project.browserApp)}" target="_blank" rel="noopener noreferrer">Play in browser</a>`
    );
  }
  if (project.releaseAsset) {
    actions.push(
      `              <a class="btn btn-secondary btn-sm" href="${REPO_URL}/releases/download/${RELEASE_TAG}/${escapeHtml(project.releaseAsset)}" target="_blank" rel="noopener noreferrer" title="macOS arm64 binary from ${RELEASE_TAG}">Download binary</a>`
    );
  }
  actions.push(
    `              <a class="text-link" href="${readmeUrl}" target="_blank" rel="noopener noreferrer">Read the README \u2192</a>`
  );

  const lines = [
    `          <article class="feature-card showcase-item" data-reveal data-reveal-delay="${delay}">`,
    `            <img class="showcase-shot" src="assets/showcase/${escapeHtml(project.screenshot)}" alt="${escapeHtml(project.screenshotAlt)}" width="${project.screenshotWidth}" height="${project.screenshotHeight}" loading="lazy">`,
    '            <div class="showcase-item-meta">',
    ...project.tags.map((tag) => `              <span class="tag">${escapeHtml(tag)}</span>`),
    '            </div>',
    `            <h3>${escapeHtml(project.slug)}</h3>`,
    `            <p>${escapeHtml(project.summary)}</p>`,
    '            <div class="showcase-item-actions">',
    ...actions,
    '            </div>'
  ];
  if (project.run) {
    lines.push(`            <code class="showcase-run">${escapeHtml(project.run)}</code>`);
  }
  lines.push('          </article>');
  return lines.join('\n');
}

export function renderShowcase(manifest) {
  const projects = productionProjects(manifest);
  const pending = manifest.projects.filter((project) => !project.production);
  const count = `${projects.length} production apps &amp; games built in C+`;
  const cards = [
    '          <!-- Generated from website/showcase.projects.json by website/scripts/render-showcase.mjs. Only projects with "production": true are listed. -->',
    ...projects.map(renderCard),
    pending.length
      ? `          <!-- Waiting for the production bar: ${pending.map((project) => project.slug).join(', ')}. Flip "production" to true in website/showcase.projects.json as each one is verified. -->`
      : '          <!-- Every project in website/showcase.projects.json currently passes the production bar. -->'
  ].join('\n');
  return { count, cards, projects, pending };
}

export function replaceBetween(html, startMarker, endMarker, body) {
  const start = html.indexOf(startMarker);
  const end = html.indexOf(endMarker);
  if (start < 0 || end < 0 || end < start) {
    throw new Error(`markers not found in order: ${startMarker} ... ${endMarker}`);
  }
  const afterStart = start + startMarker.length;
  return html.slice(0, afterStart) + '\n' + body + '\n          ' + html.slice(end);
}

export function buildIndex(html, manifest) {
  const { count, cards } = renderShowcase(manifest);
  let next = replaceBetween(html, MARKERS.countStart, MARKERS.countEnd, count);
  next = replaceBetween(next, MARKERS.cardsStart, MARKERS.cardsEnd, cards);
  return next;
}

function main() {
  const check = process.argv.includes('--check');
  const manifest = loadManifest();
  const html = fs.readFileSync(indexPath, 'utf8');
  const next = buildIndex(html, manifest);
  if (check) {
    if (next !== html) {
      console.error('website/index.html is out of date with website/showcase.projects.json; run `node website/scripts/render-showcase.mjs`');
      process.exit(1);
    }
    console.log(`showcase is up to date (${productionProjects(manifest).length} production projects)`);
    return;
  }
  fs.writeFileSync(indexPath, next);
  console.log(`rendered ${productionProjects(manifest).length} production projects into website/index.html`);
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  main();
}
