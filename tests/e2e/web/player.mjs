// Plays with the web client in a real browser, for WebClient.cpp:
//
//   node player.mjs <folder of Playwright> <folder of the web client> <browser>
//
// Reads requests from the standard input, one line of JSON each, and answers
// each with a line too: {"value": ...} or {"error": "..."}. Ends with the input.
//
// The client draws everything itself, so the page has no real buttons or texts.
// This finds them through what Qt tells screen readers, and then uses the mouse
// and the keyboard at that place.

import { createReadStream } from 'node:fs';
import { stat } from 'node:fs/promises';
import { createServer } from 'node:http';
import { extname, join, normalize } from 'node:path';
import { createInterface } from 'node:readline';
import { pathToFileURL } from 'node:url';

const [playwright, folder, browserName] = process.argv.slice(2);
const { chromium, webkit } = await import(pathToFileURL(join(playwright, 'index.mjs')));
const patience = 5000;

const contentTypes = {
	'.html': 'text/html; charset=utf-8',
	'.js': 'text/javascript',
	'.svg': 'image/svg+xml',
	'.wasm': 'application/wasm',
};

async function startWebServer() {
	const server = createServer(async (request, response) => {
		const path = normalize(new URL(request.url, 'http://localhost').pathname);
		const file = join(folder, path.endsWith('/') || path.endsWith('\\') ? 'index.html' : path);
		if (!(await stat(file).catch(() => null))?.isFile()) {
			response.writeHead(404).end();
			return;
		}
		response.writeHead(200, { 'Content-Type': contentTypes[extname(file)] ?? 'application/octet-stream' });
		createReadStream(file).pipe(response);
	});
	await new Promise((resolve) => server.listen(0, '127.0.0.1', resolve));
	return server;
}

function launchBrowser() {
	switch (browserName) {
		case 'chromium':
			return chromium.launch();
		case 'webkit':
			return webkit.launch();
		case 'chrome':
			return chromium.launch({ channel: 'chrome' });
		default:
			throw new Error(`no browser ${browserName}, only chromium, webkit and chrome`);
	}
}

// Runs in the page. Finds what is on the screen: buttons, fields and texts,
// with their places.
function findItems() {
	const items = [];
	const visit = (parent) => {
		for (const element of parent.children) {
			if (element.inert || element.ariaHidden === 'true') {
				continue;
			}
			const { x, y, width, height } = element.getBoundingClientRect();
			const place = { x: x + width / 2, y: y + height / 2 };
			if (width > 1 && height > 1) {
				const label = element.getAttribute('aria-label') ?? '';
				if (element.tagName === 'BUTTON') {
					items.push({ kind: 'button', text: label, enabled: element.ariaDisabled !== 'true', ...place });
				} else if (element.tagName === 'INPUT') {
					const description = element.getRootNode().getElementById(element.getAttribute('aria-describedby'));
					items.push({ kind: 'field', label: description?.textContent, text: element.value, ...place });
				} else {
					const text = [...element.childNodes].filter((node) => node.nodeType === Node.TEXT_NODE).map((node) => node.data).join('');
					if (text.trim() !== '') {
						items.push({ kind: 'text', text, ...place });
					}
				}
			}
			if (element.shadowRoot) {
				visit(element.shadowRoot);
			}
			visit(element);
		}
	};
	visit(document.body);
	return items;
}

// Runs in the page. Returns true once Qt has been told that there is a screen
// reader, which is what this button is for.
function enableScreenReader() {
	const find = (parent) => {
		for (const element of parent.querySelectorAll('*')) {
			if (element.tagName === 'BUTTON' && element.textContent === 'Enable Screen Reader') {
				return element;
			}
			const found = element.shadowRoot && find(element.shadowRoot);
			if (found) {
				return found;
			}
		}
		return null;
	};
	const button = find(document);
	button?.click();
	return button !== null;
}

// Runs in the page. Presses the key for this letter.
function pressKeyFor(letter) {
	let target = document.activeElement;
	while (target.shadowRoot?.activeElement) {
		target = target.shadowRoot.activeElement;
	}
	for (const type of ['keydown', 'keyup']) {
		target.dispatchEvent(new KeyboardEvent(type, { key: letter, bubbles: true, composed: true, cancelable: true }));
	}
}

// Runs in the page. Waits until everything that has changed so far is drawn.
// Items get their new places just before that, and a click before would miss.
function waitUntilDrawn() {
	return new Promise((resolve) => requestAnimationFrame(() => requestAnimationFrame(() => resolve())));
}

const webServer = await startWebServer();
const problems = [];
let browser;
let page;

const sleep = (milliseconds) => new Promise((resolve) => setTimeout(resolve, milliseconds));

async function waitFor(condition, milliseconds = patience) {
	const end = Date.now() + milliseconds;
	for (;;) {
		const result = await condition();
		if (result || Date.now() >= end) {
			return result;
		}
		await sleep(20);
	}
}

const find = async (condition) => (await page.evaluate(findItems)).find(condition);

// Waits until the item is there and no longer moves.
async function waitForItem(condition, description, milliseconds = patience) {
	let before;
	const item = await waitFor(async () => {
		await page.evaluate(waitUntilDrawn);
		const now = await find(condition);
		const still = now && before && now.x === before.x && now.y === before.y;
		before = now;
		return still && now;
	}, milliseconds);
	if (!item) {
		throw new Error(`doesn't show ${description}, only ${JSON.stringify((await page.evaluate(findItems)).map(({ text }) => text))}`);
	}
	return item;
}

async function typeText(text) {
	for (const letter of text) {
		if (/[ -~]/.test(letter)) {
			await page.keyboard.type(letter);
		} else {
			// Playwright only knows the keys of an English keyboard. It enters
			// other letters without a key, which Qt ignores while there is a
			// screen reader.
			await page.evaluate(pressKeyFor, letter);
		}
	}
}

const isButton = (text) => (item) => item.kind === 'button' && item.text === text && item.enabled;

const actions = {
	async open({ pageServer }) {
		browser = await launchBrowser();
		page = await browser.newPage({ viewport: { width: 720, height: 560 } });
		page.on('pageerror', (error) => problems.push(error.message));
		page.on('crash', () => problems.push('the page crashed'));
		page.on('console', (message) => {
			if (message.type() === 'error') {
				console.error(message.text());
			}
			// Such as from the preset sanitize-web.
			if (/Sanitizer:|runtime error:/.test(message.text())) {
				problems.push(message.text());
			}
		});
		await page.goto(`http://${pageServer || `127.0.0.1:${webServer.address().port}`}/`);
		if (!(await waitFor(() => page.evaluate(enableScreenReader), 30000))) {
			throw new Error("doesn't start");
		}
		await waitForItem(isButton('Connect'), 'the first page', 30000);
	},

	async type({ label, text }) {
		const isField = (item) => item.kind === 'field' && item.label === label;
		const { x, y } = await waitForItem(isField, `the field ${label}`);
		await page.mouse.click(x, y);
		await page.keyboard.press('ControlOrMeta+A');
		await page.keyboard.press('Backspace');
		await typeText(text);
		if (!(await waitFor(() => find((item) => isField(item) && item.text === text)))) {
			throw new Error(`typing into ${label} doesn't work, it has "${(await find(isField))?.text}"`);
		}
	},

	typeAtOnce: ({ text }) => typeText(text),
	pressEnter: () => page.keyboard.press('Enter'),

	async click({ button }) {
		const { x, y } = await waitForItem(isButton(button), `the button ${button}`);
		await page.mouse.click(x, y);
	},

	shows: async ({ text, patience }) => Boolean(await waitFor(() => find((item) => item.text.includes(text)), patience)),
	canClick: async ({ button }) => Boolean(await find(isButton(button))),
	close: () => page.close(),
	screenshot: ({ path }) => page.screenshot({ path }),
};

for await (const line of createInterface({ input: process.stdin })) {
	let reply;
	try {
		const { action, ...request } = JSON.parse(line);
		const value = await actions[action](request);
		reply = problems.length > 0 ? { error: problems.join('; ') } : { value: value ?? null };
	} catch (error) {
		reply = { error: [error.message, ...problems].join('; ') };
	}
	process.stdout.write(JSON.stringify(reply) + '\n');
}

await browser?.close();
webServer.close();
webServer.closeAllConnections();
