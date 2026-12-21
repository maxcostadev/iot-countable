import { expect, test } from '@playwright/test'
import { LOGIN } from '../mock/server.mjs'

const WIDTHS = [320, 360, 390, 720, 899, 900, 1280]
const TABS = ['Início', 'Medições', 'Configurações', 'Histórico']
// o maior que a placa aceita, sem espaço nem hífen onde quebrar a linha
const LONG_NAME = 'a'.repeat(24)
const LONG_SSID = 'W'.repeat(32)

const mock = (request, state) => request.post('/__mock', { data: state })

// trocar de placa devolve os ajustes de fábrica
async function reset(request, state = {}) {
  const arrival = state.arrival ?? false
  await mock(request, { arrival: !arrival })
  await mock(request, { arrival, offline: false, down: false, failSave: false, ...state })
}

test.beforeEach(({ request }) => reset(request))

const button = (page, name) => page.getByRole('button', { name, exact: true })

async function login(page) {
  await page.goto('/')
  await page.getByLabel('Usuário').fill(LOGIN.user)
  await page.locator('#pw').fill(LOGIN.password)
  await button(page, 'Entrar').click()
  await expect(page.locator('#app .hero')).toBeVisible()
}

async function open(page, tab) {
  await button(page, tab).click()
  if (tab === 'Configurações') await expect(page.getByLabel('Nome da placa')).toBeVisible()
}

// o que passa das bordas da janela ou não cabe na própria caixa
function cutOff(page) {
  return page.evaluate(() => {
    const width = document.documentElement.clientWidth
    const found = []
    if (document.documentElement.scrollWidth > width) found.push('page scrolls sideways')
    const scope = document.querySelector('dialog[open]') ?? document.body
    for (const element of scope.querySelectorAll('*')) {
      if (element.closest('svg')) continue
      const box = element.getBoundingClientRect()
      if (box.width === 0) continue
      const name = `${element.tagName} ${element.textContent.slice(0, 30)}`
      if (box.left < -0.5 || box.right > width + 0.5) found.push(`outside: ${name}`)
      // campos e o invólucro deles rolam por dentro; a ilustração é recortada de propósito
      if (element.matches('input, .hero')) continue
      const inline = getComputedStyle(element).display === 'inline'
      if (!inline && element.scrollWidth > element.clientWidth + 1) found.push(`clipped: ${name}`)
    }
    const hero = document.querySelector('.hero')
    if (hero) {
      const frame = hero.getBoundingClientRect()
      for (const line of hero.querySelectorAll('h1, p')) {
        const box = line.getBoundingClientRect()
        if (box.bottom > frame.bottom || box.right > frame.right) found.push('hero text cut')
      }
    }
    return found
  })
}

test('ui39 loads everything from the board', async ({ page, baseURL }) => {
  const requests = []
  page.on('request', request => requests.push(request.url()))
  await login(page)
  for (const tab of TABS) await open(page, tab)
  await page.waitForResponse('**/api/status')
  const board = new URL(baseURL).origin
  expect(requests.filter(url => !url.startsWith('data:') && new URL(url).origin !== board))
    .toEqual([])
  expect(requests).toContain(`${board}/api/status`)
  expect(requests).toContain(`${board}/api/config`)
})

for (const arrival of [false, true]) {
  test(`ui42 no screen overflows from 320 to 1280 px (${arrival ? 'arrival' : 'departure'})`,
    async ({ page, request }) => {
      test.slow()
      await reset(request, { arrival, offline: true })
      // nomes no tamanho máximo, para o pior caso de largura
      await request.post('/api/login', { form: LOGIN })
      await request.post('/api/params', { form: { device_id: LONG_NAME } })
      await request.post('/api/reboot')
      await request.post('/api/login', { form: LOGIN })
      await request.post('/api/wifi', { form: { ssid: LONG_SSID, password: '' } })

      for (const width of WIDTHS) {
        await page.context().clearCookies()
        await page.setViewportSize({ width, height: 700 })
        await page.goto('/')
        await expect(button(page, 'Entrar')).toBeVisible()
        expect(await cutOff(page), `login at ${width}`).toEqual([])

        for (const offline of [true, false]) {
          await mock(request, { offline })
          await login(page)
          for (const tab of TABS) {
            await open(page, tab)
            expect(await cutOff(page), `${tab} at ${width}, offline ${offline}`).toEqual([])
          }
          await page.context().clearCookies()
        }

        await login(page)
        await open(page, 'Configurações')
        await button(page, 'Salvar ajustes').click()
        await expect(page.locator('#toast')).toBeVisible()
        expect(await cutOff(page), `toast at ${width}`).toEqual([])
        await button(page, 'Reiniciar a placa').click()
        await expect(page.locator('dialog')).toBeVisible()
        expect(await cutOff(page), `dialog at ${width}`).toEqual([])
      }
    })
}

test('ui43 tabs move to the side at 900 px', async ({ page }) => {
  await login(page)
  const nav = page.getByRole('navigation')

  await page.setViewportSize({ width: 899, height: 700 })
  const bottom = await nav.boundingBox()
  expect([bottom.x, bottom.width, bottom.y + bottom.height]).toEqual([0, 899, 700])
  expect(bottom.height).toBeLessThan(100)

  await page.setViewportSize({ width: 900, height: 700 })
  const side = await nav.boundingBox()
  expect([side.x, side.y, side.width, side.height]).toEqual([0, 0, 232, 700])
  expect((await page.locator('main').boundingBox()).x).toBeGreaterThanOrEqual(232)
})

test('ui44 reduced motion stops the drawing', async ({ page }) => {
  const animation = () => page.locator('#chair').evaluate(e => e.getAnimations().length)

  await page.emulateMedia({ reducedMotion: 'no-preference' })
  await login(page)
  expect(await animation()).toBe(1)

  await page.emulateMedia({ reducedMotion: 'reduce' })
  await expect.poll(animation).toBe(0)
})

// Percorre a tela só com Tab. Cada controle visível é alcançado e mostra o foco.
async function tabThrough(page) {
  const total = await page.evaluate(() => {
    const scope = document.querySelector('dialog[open]') ?? document
    const controls = [...scope.querySelectorAll('button, input, a[href]')]
    controls.forEach((control, index) => { control.dataset.n = index })
    document.activeElement.blur()
    return controls.length
  })
  const seen = new Set()
  for (let press = 0; press < total * 2 + 4 && seen.size < total; press++) {
    await page.keyboard.press('Tab')
    const focus = await page.evaluate(() => {
      const element = document.activeElement
      const style = getComputedStyle(element)
      return { n: element.dataset.n, style: style.outlineStyle, width: style.outlineWidth }
    })
    if (focus.n === undefined) continue
    expect([focus.style, focus.width]).toEqual(['solid', '3px'])
    seen.add(focus.n)
  }
  expect(seen.size).toBe(total)
  return total
}

async function activate(page, locator, key = 'Enter') {
  await locator.focus()
  await page.keyboard.press(key)
}

test('ui45 every control works from the keyboard', async ({ page }) => {
  await page.goto('/')
  await expect(button(page, 'Entrar')).toBeVisible()
  expect(await tabThrough(page)).toBe(4)
  await page.getByLabel('Usuário').focus()
  await page.keyboard.type(LOGIN.user)
  await page.keyboard.press('Tab')
  await page.keyboard.type(LOGIN.password)
  await page.keyboard.press('Tab')
  await page.keyboard.press('Space') // Mostrar
  await expect(page.locator('#pw')).toHaveAttribute('type', 'text')
  await activate(page, button(page, 'Entrar'))
  await expect(page.locator('#app .hero')).toBeVisible()

  for (const tab of TABS) {
    await activate(page, button(page, tab))
    await expect(button(page, tab)).toHaveAttribute('aria-current', 'page')
    if (tab === 'Configurações') await expect(page.getByLabel('Nome da placa')).toBeVisible()
    await tabThrough(page)
  }

  await activate(page, button(page, 'Configurações'))
  await page.getByLabel('Nome da rede', { exact: true }).focus()
  await page.keyboard.press('Enter')
  await expect(page.locator('#toast')).toHaveText('Rede salva. Conectando')
  await page.getByLabel('Menor corte que conta').fill('80')
  await activate(page, button(page, 'Salvar ajustes'))
  await expect(page.locator('#toast')).toHaveText('Ajustes salvos')

  // o aviso Falta reiniciar tem o segundo botão
  await activate(page, page.locator('.note button'))
  await expect(page.locator('dialog')).toBeVisible()
  expect(await tabThrough(page)).toBe(2)
  await page.keyboard.press('Escape')
  await expect(page.locator('dialog')).toHaveCount(0)

  await activate(page, button(page, 'Reiniciar a placa'))
  await activate(page, button(page, 'Cancelar'))
  await expect(page.locator('dialog')).toHaveCount(0)

  await activate(page, button(page, 'Sair'))
  await expect(button(page, 'Entrar')).toBeVisible()

  // confirmar pelo teclado reinicia, e o login volta
  await page.getByLabel('Usuário').fill(LOGIN.user)
  await page.locator('#pw').fill(LOGIN.password)
  await page.keyboard.press('Enter')
  await activate(page, button(page, 'Configurações'))
  await activate(page, button(page, 'Reiniciar a placa'))
  await expect(page.locator('dialog')).toBeVisible()
  await activate(page, page.locator('dialog .go'))
  await expect(button(page, 'Entrar')).toBeVisible()
})
