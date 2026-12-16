/* Private, offline casting deck. Never deletes or rewrites audio. */
(() => {
  'use strict'
  const $ = id => document.getElementById(id)
  const deck = window.voiceDeck
  if (!deck?.takes?.length) {
    $('card').hidden = true
    $('finish').hidden = false
    $('finishTitle').textContent = 'Missing recordings'
    $('finishText').textContent = 'Unzip the whole review folder, then open index.html inside it.'
    $('resume').hidden = true
    document.querySelector('.actions').hidden = true
    return
  }
  const {takes, actors, scenes, edition} = deck
  const rooms = takes.every(t => t.room && t.roomPeaks?.length)
  $('room').hidden = !rooms
  const byID = new Map(takes.map(t => [t.id, t]))
  const speaker = t => actors[t.role]
  const groupName = group => group === 'Militia' ? 'Militia' : 'Raiders'
  const actorName = a => a.group === 'Raider' ? a.name : a.name + ' · ' + a.role
  const num = x => x.toLocaleString('en-GB')
  const clip = (x, low, high) => Math.max(low, Math.min(high, x))
  const icon = (node, id) => node.querySelector('use').setAttribute('href', '#i-' + id)
  const label = (node, text) => { node.title = text; node.setAttribute('aria-label', text) }
  const statuses = {pending:'Unreviewed', approved:'Approved', ditched:'Ditched', notes:'With notes', all:'All takes'}
  const shortlists = {sampler:'Cast sampler', check:'Listen again', pilot:'Pilot lines', fresh:'New recordings'}
  const mouth = t => Boolean(t?.inside && t.outside && t.insidePeaks?.length && t.outsidePeaks?.length)
  if (rooms && takes.some(mouth)) statuses.undertide = 'Undertide screams'
  Object.assign(statuses,shortlists)
  const castingOrder = new Map(deck.sampler.map((id,i) => [id,i]))
  const filters = {cast:'all', scene:'all', status:'pending'}
  const prefix = 'dc.voice.v1.'
  const format = 'dead-current/review/1'
  const choices = new Map()
  const recorded = new Set(['pending', 'approved', 'ditched'])
  const noMotion = window.matchMedia('(prefers-reduced-motion: reduce)')
  let volatile = false
  let messageTimer
  function toast(message, ms = 2300) {
    clearTimeout(messageTimer)
    $('toast').textContent = message
    $('toast').hidden = !message
    if (ms) messageTimer = setTimeout(() => { $('toast').hidden = true }, ms)
  }
  function warnStorage() {
    if (volatile) return
    volatile = true
    $('saved').textContent = 'Export to save'
    $('saved').classList.add('error')
    toast('Browser storage is unavailable. Export a backup before closing.', 6500)
  }
  function load(key, fallback = null) {
    try {
      const text = localStorage.getItem(prefix + key)
      return text === null ? fallback : JSON.parse(text)
    } catch { warnStorage(); return fallback }
  }
  function save(key, value) {
    try { localStorage.setItem(prefix + key, JSON.stringify(value)) }
    catch { warnStorage() }
  }
  const validRecord = (r, t) => t && r?.hash === t.hash && recorded.has(r.verdict) &&
    typeof r.note === 'string' && r.note.length <= 500 && Number.isSafeInteger(r.at) && r.at > 0
  const blank = t => ({hash:t.hash, verdict:'pending', note:'', at:0})
  function readChoice(t) {
    const entry = load(t.id)
    return validRecord(entry, t) ? entry : blank(t)
  }
  for (const t of takes) choices.set(t.id, readChoice(t))
  const get = t => choices.get(t.id)
  const checkFilters = obj => obj && (obj.cast === 'all' ||
    actors.some(a => [a.key, a.group].includes(obj.cast))) &&
    (obj.scene === 'all' || Object.hasOwn(scenes, obj.scene)) && Object.hasOwn(statuses, obj.status)
  const last = load('session') || {}
  if (checkFilters(last.filters)) {
    for (const key of Object.keys(filters)) filters[key] = last.filters[key]
  }
  const settings = {
    mix:last.mix === 'dry' ? 'dry' : rooms && last.mix === 'room' ? 'room' : 'gear',
    auto:last.auto !== false,
    volume:Number.isFinite(last.volume) ? clip(last.volume, 0, 100) : 75,
    muted:last.muted === true
  }
  let history = Array.isArray(last.undo) ? last.undo.filter(h => {
    const t = byID.get(h?.id)
    return t && h?.before && checkFilters(h.filters) && validRecord({...h.before, at:1}, t)
  }).slice(-180) : []
  let current = byID.get(last.id), queue = [], busy = false, started = false
  function persist() {
    save('session', {...settings, id:current?.id, filters, undo:history})
    $('undo').disabled = history.length === 0
  }
  function store(t, value, remember = true) {
    const before = get(t)
    if (remember) {
      history.push({id:t.id, before, after:value.at, filters:{...filters}})
      if (history.length > 180) history.shift()
    }
    choices.set(t.id, value)
    save(t.id, value)
  }
  function change(t, values) {
    const old = get(t)
    store(t, {...old, ...values, at:Math.max(Date.now(), old.at+1)})
  }
  function inList(t, list) {
    if (list === 'sampler') return castingOrder.has(t.id)
    if (list === 'check') return Boolean(t.check)
    if (list === 'pilot') return t.pilot
    if (list === 'fresh') return !t.pilot
    return true
  }
  function matches(t, f = filters) {
    const a = speaker(t)
    if (f.cast !== 'all' && f.cast !== a.group && f.cast !== a.key) return false
    if (f.scene !== 'all' && f.scene !== t.scene) return false
    if (f.status === 'all') return true
    if (f.status === 'undertide') return mouth(t)
    if (f.status === 'notes') return Boolean(get(t).note)
    if (Object.hasOwn(shortlists,f.status)) return get(t).verdict === 'pending' && inList(t,f.status)
    return f.status === get(t).verdict
  }
  function rebuild(id = current?.id) {
    queue = takes.filter(t => matches(t))
    // With a specific cue selected, hear each character attempt the same beat
    // before advancing to the next variation. Paired challenges share ordinals.
    if (filters.status === 'sampler') {
      queue.sort((a,b) => castingOrder.get(a.id)-castingOrder.get(b.id))
    } else if (filters.scene !== 'all') {
      const beat = t => t.beat ?? Number(t.id.slice(-2))
      queue.sort((a,b) => beat(a) - beat(b) || a.role - b.role)
    }
    current = (id && queue.find(t => t.id === id)) || queue[0]
  }
  function totals() {
    let approved = 0, ditched = 0, notes = 0
    for (const v of choices.values()) {
      if (v.verdict === 'approved') approved++
      if (v.verdict === 'ditched') ditched++
      if (v.note) notes++
    }
    return {approved, ditched, done:approved+ditched, pending:takes.length-approved-ditched, notes}
  }
  function drawStats() {
    const {done, approved, ditched} = totals()
    $('total').textContent = num(takes.length)
    $('done').textContent = num(done)
    $('approvedCount').textContent = num(approved)
    $('ditchedCount').textContent = num(ditched)
    $('approvedBar').style.width = 100*approved/takes.length + '%'
    $('ditchedBar').style.width = 100*ditched/takes.length + '%'
    const bar = document.querySelector('.rail')
    bar.setAttribute('aria-valuemax', takes.length)
    bar.setAttribute('aria-valuenow', done)
    const actor = actors.find(a => a.key === filters.cast)
    const labels = {
      cast: actor ? actorName(actor) : filters.cast === 'all' ? 'All voices' : groupName(filters.cast),
      scene: scenes[filters.scene] || 'All situations', status:statuses[filters.status]
    }
    for (const [key, text] of Object.entries(labels)) {
      const node = $(key + 'Filter')
      node.querySelector('span').textContent = text
      node.classList.toggle('active', filters[key] !== (key === 'status' ? 'pending' : 'all'))
      label(node, text)
    }
    $('position').textContent = num(queue.length) + (queue.length === 1 ? ' take' : ' takes') + ' in queue'
    $('undo').disabled = history.length === 0
  }

  // Preloaded local mixes for just the current card. Switching mixes
  // seeks the other file to the same time. No streaming or fetch under file://.
  const players = {dry:new Audio(), gear:new Audio()}
  if (rooms) players.room = new Audio()
  const active = () => players[settings.mix]
  const submerged = () => filters.status === 'undertide' && mouth(current)
  const version = mode => submerged() && mode !== 'dry' ? (mode === 'gear' ? 'inside' : 'outside') : mode
  let frame = 0, playTicket = 0
  const seconds = s => '0:' + (Math.round(s*10)/10).toFixed(1).padStart(4, '0')
  const length = p => Number.isFinite(p.duration) ? p.duration : (current?.length || 1) + (p === players.room || (p === players.gear && submerged()) ? .45 : 0)
  function drawWave() {
    if (!current) return
    const audio = active(), canvas = $('peaks')
    const dpr = Math.min(2, window.devicePixelRatio || 1)
    const width = Math.round(canvas.clientWidth*dpr), height = Math.round(canvas.clientHeight*dpr)
    if (!width || !height) return
    if (canvas.width !== width || canvas.height !== height) { canvas.width = width; canvas.height = height }
    const ctx = canvas.getContext('2d')
    const time = audio.currentTime || 0, duration = length(audio)
    const progress = audio.ended ? 1 : clip(time/duration, 0, 1)
    $('seek').value = Math.round(1000*progress)
    $('seek').setAttribute('aria-valuetext', seconds(time) + ' of ' + seconds(duration))
    $('elapsed').textContent = seconds(time)
    $('duration').textContent = seconds(duration)
    ctx.clearRect(0,0,width,height)
    const peaks = current[version(settings.mix)+'Peaks'] || current.peaks
    const bars = Math.min(peaks.length,Math.max(1,Math.floor(canvas.clientWidth/3.55)))
    const stride = width/bars, w = Math.max(1,Math.floor(stride*.64))
    for (let i=0; i<bars; ++i) {
      const k = peaks.length / bars
      const amp = Math.max(...peaks.slice(Math.floor(k*i), Math.ceil(k*(i+1))))
      const h = Math.round(Math.max(2*dpr, Math.min(1, (amp / 85)**.8)*height*.92))
      ctx.fillStyle = i/bars < progress ? '#75f9cc' : '#98aaa9'
      ctx.fillRect(Math.floor(i*stride),Math.floor((height-h)/2),w,h)
    }
    ctx.fillStyle = '#ff4777'
    ctx.fillRect(Math.min(width-2*dpr, Math.round(progress*width)),0,2*dpr,height)
  }
  function paintPlayer() {
    cancelAnimationFrame(frame)
    const audio = active()
    icon($('play'), audio.paused ? (audio.ended ? 'playback' : 'play') : 'pause')
    label($('play'), audio.paused ? (audio.ended ? 'Replay' : 'Play') : 'Pause')
    const tick = () => {
      drawWave()
      if (!audio.paused && !audio.ended) frame = requestAnimationFrame(tick)
    }
    tick()
  }
  function stopAudio() {
    ++playTicket
    players.dry.pause()
    players.gear.pause()
    cancelAnimationFrame(frame)
  }
  function canReview() {
    return current && !busy && !$('modal').open && !active().error
  }
  function checkAudio() {
    const fail = Boolean(current && active().error)
    $('audioError').hidden = !fail
    $('audioError').textContent = fail ? 'Audio missing. Try the other mix or skip.' : ''
    for (const id of ['approve','ditch','replay','play','seek']) $(id).disabled = !current || fail
    $('skip').disabled = queue.length < 2
  }
  async function play(reset = false) {
    if (!current || $('modal').open) return
    const p = active()
    if (p.error) { checkAudio(); return }
    if (reset || p.ended) p.currentTime = 0
    const ticket = ++playTicket
    try {
      await p.play()
      if (ticket === playTicket) started = true
    } catch (error) {
      if (ticket === playTicket && error.name !== 'AbortError') {
        toast(p.error ? 'Preview failed. Check the audio folder.' : 'Press Play to enable audio.')
        checkAudio()
      }
    }
  }
  function togglePlay() {
    if (!current) return
    if (active().paused) play()
    else stopAudio()
  }
  for (const p of Object.values(players)) {
    p.preload = 'auto'
    for (const event of ['play','pause','ended','loadedmetadata','seeked','error','canplay']) {
      p.addEventListener(event, () => {
        if (p !== active()) return
        checkAudio()
        paintPlayer()
      })
    }
  }
  function drawSettings() {
    for (const key of Object.keys(players)) {
      $(key).setAttribute('aria-pressed', key === settings.mix)
      players[key].volume = settings.volume/100
      players[key].muted = settings.muted
    }
    const silent = settings.muted || !settings.volume
    icon($('mute'), silent ? 'muted' : 'audio')
    label($('mute'), silent ? 'Unmute' : 'Mute')
    $('level').value = settings.volume
    $('level').style.setProperty('--v', settings.volume+'%')
    $('auto').setAttribute('aria-checked', settings.auto)
  }
  function switchMix(mode) {
    if (!current || settings.mix === mode) return
    const p = active(), ended = p.ended, run = !p.paused || ended
    const offset = ended ? 0 : p.currentTime
    stopAudio()
    settings.mix = mode
    drawSettings()
    checkAudio()
    if (!active().error) active().currentTime = offset < length(active()) ? offset : 0
    paintPlayer()
    persist()
    if (run) play()
  }
  $('play').onclick = togglePlay
  $('replay').onclick = () => play(true)
  $('dry').onclick = () => switchMix('dry')
  $('gear').onclick = () => switchMix('gear')
  if (rooms) $('room').onclick = () => switchMix('room')
  $('level').oninput = () => {
    settings.volume = Number($('level').value)
    settings.muted = false
    drawSettings()
    persist()
  }
  $('mute').onclick = () => {
    if (!settings.volume) { settings.volume = 75; settings.muted = false }
    else settings.muted = !settings.muted
    drawSettings()
    persist()
  }
  $('seek').oninput = () => {
    const audio = active()
    if (!audio.error) audio.currentTime = length(audio)*Number($('seek').value)/1000
    drawWave()
  }
  $('auto').onclick = () => {
    settings.auto = !settings.auto
    drawSettings()
    persist()
    toast(settings.auto ? 'Following takes will play automatically.' : 'Press Play to hear each take.')
  }
  new ResizeObserver(drawWave).observe($('wave'))

  function drawNote() {
    const {note, verdict} = get(current)
    const check = current.check
    $('note').classList.toggle('active', Boolean(note || check))
    label($('note'), [check, note].filter(Boolean).join(' · ') || 'Add a note (N)')
    $('verdict').textContent = verdict === 'pending' ? '' : statuses[verdict]
    $('verdict').className = verdict
    $('direction').textContent = current.direction
    $('check').hidden = !check
    $('check').textContent = check ? 'Listen again' : ''
    $('check').title = check || ''
  }
  function present(autoplay = false) {
    stopAudio()
    drawStats()
    $('card').hidden = !current
    $('finish').hidden = Boolean(current)
    document.querySelector('.actions').hidden = !current
    checkAudio()
    persist()
    if (!current) {
      const {pending} = totals()
      const pendingOnly = filters.status === 'pending' || Object.hasOwn(shortlists,filters.status)
      const complete = !pending && pendingOnly
      const empty = pendingOnly && takes.some(t => matches(t, {...filters,status:'all'}) && inList(t,filters.status))
      $('finishTitle').textContent = complete ? 'Every take reviewed' : empty ? 'Queue complete' : 'No matching takes'
      $('finishText').textContent = complete ? 'Save a backup of your decisions and notes.' :
        pending ? num(pending) + ' takes left across the full cast.' : 'Change the voice, situation or review filter.'
      $('resume').textContent = complete ? 'Export decisions' : pending ? 'Show all unreviewed' : 'Browse all takes'
      $('announce').textContent = $('finishTitle').textContent
      return
    }
    const a = speaker(current)
    $('head').src = 'media/heads/' + a.art + '.webp'
    $('group').textContent = a.group
    $('name').textContent = a.name
    $('name').classList.toggle('long', a.name.length > 13)
    $('role').textContent = a.role
    $('actor').textContent = a.voice
    $('scene').textContent = scenes[current.scene]
    $('scene').title = current.id
    $('words').textContent = '“' + current.words + '”'
    $('words').classList.toggle('long', current.words.length > 43)
    $('gear').textContent = submerged() ? 'Inside' : a.filter === 'Pressure mask' ? 'Pressure' : a.filter
    $('room').textContent = submerged() ? 'Outside' : 'Room'
    label($('gear'),submerged() ? 'Inside the Undertide (F)' : a.filter + ' · Game gear filter (F)')
    label($('room'),submerged() ? 'Outside, five metres away (G)' : 'Relay 09 · Gear and stereo room acoustics (G)')
    drawNote()
    for (const [mode, p] of Object.entries(players)) {
      const mix = version(mode)
      p.src = 'audio/' + (current[mix] || current.file + '-' + mix) + '.mp3'
      p.load()
    }
    drawSettings()
    paintPlayer()
    $('announce').textContent = actorName(a) + '. ' + scenes[current.scene] + '. ' + current.words
    if (autoplay && settings.auto && started) play()
  }
  function select(f, id, autoplay = false) {
    Object.assign(filters, {cast:f.cast ?? filters.cast, scene:f.scene ?? filters.scene, status:f.status ?? filters.status})
    rebuild(id || '')
    present(autoplay)
  }
  function decision(verdict) {
    if (!canReview()) { snapBack(); return }
    const t = current, before = readChoice(t)
    if (!volatile && before.at !== get(t).at) {
      choices.set(t.id, before)
      snapBack()
      rebuild()
      present()
      toast('Another tab changed this take. Check it again.')
      return
    }
    const next = queue[(queue.indexOf(current)+1) % queue.length]
    if (get(t).verdict !== verdict) change(t, {verdict})
    // Commit the vote and next position before animating so closing the window
    // mid-swipe cannot lose a decision. Only the outgoing visual stays behind.
    rebuild(next.id)
    persist()
    stopAudio()
    busy = true
    const dir = verdict === 'approved' ? 1 : -1
    stamp(dir, 1)
    const card = $('card')
    card.classList.remove('dragging')
    const finish = () => {
      resetCard()
      present(true)
      busy = false
      if (current && !noMotion.matches) {
        card.animate([{opacity:.45,transform:'scale(.975)'},{opacity:1,transform:'scale(1)'}],
                     {duration:135,easing:'ease-out'})
      }
    }
    if (noMotion.matches) finish()
    else {
      const target = 'translateX(' + dir*(innerWidth+card.offsetWidth)/2 + 'px) rotate(' + dir*17 + 'deg)'
      card.animate([{transform:card.style.transform || 'none'}, {transform:target,opacity:.1}],
                   {duration:190,easing:'ease-in'}).finished.then(finish, finish)
    }
  }
  function undo() {
    if (busy || $('modal').open) return
    while (history.length) {
      const previous = history.pop(), t = byID.get(previous.id)
      if (!t || previous.before.hash !== t.hash || previous.after !== get(t).at) continue
      const at = Math.max(Date.now(), get(t).at + 1)
      store(t, {...previous.before, at}, false)
      // An earlier action on this take now points to the restored version.
      for (let i=history.length-1; i>=0; i--) {
        if (history[i].id === t.id) {
          if (history[i].after === previous.before.at) history[i].after = at
          break
        }
      }
      select(previous.filters, t.id)
      toast('Undone · ' + actorName(speaker(t)), 1550)
      return
    }
    persist()
    toast('Nothing to undo.')
  }
  function skip() {
    if (!current || busy || $('modal').open) return
    if (queue.length < 2) { toast('Only one take in this queue.'); return }
    current = queue[(queue.indexOf(current)+1) % queue.length]
    present(true)
  }
  $('approve').onclick = () => decision('approved')
  $('ditch').onclick = () => decision('ditched')
  $('skip').onclick = skip
  $('undo').onclick = undo
  $('resume').onclick = () => {
    const pending = totals().pending
    if (!pending && (filters.status === 'pending' || Object.hasOwn(shortlists,filters.status))) showFiles()
    else select({cast:'all', scene:'all', status:pending ? 'pending' : 'all'})
  }
  addEventListener('storage', event => {
    if (!event.key?.startsWith(prefix)) return
    const t = byID.get(event.key.slice(prefix.length))
    if (!t) return
    choices.set(t.id, readChoice(t))
    history = history.filter(h => h.id !== t.id)
    const same = current
    rebuild()
    if (same !== current) present()
    else { drawStats(); if (current) drawNote() }
  })

  // Only the unoccupied card surface can initiate a vote. A vertical drag,
  // a scrub or a cancelled touch always leaves the take in place.
  let drag
  const card = $('card')
  function stamp(x, alpha) {
    const s = $('stamp')
    s.textContent = x > 0 ? 'Approve' : 'Ditch'
    s.className = 'stamp ' + (x > 0 ? 'approved' : 'ditched')
    s.style.opacity = alpha
  }
  function resetCard() {
    drag = null
    card.classList.remove('dragging')
    card.style.transform = ''
    $('stamp').style.opacity = 0
  }
  function snapBack() {
    const start = card.style.transform
    resetCard()
    if (start && !noMotion.matches) card.animate([{transform:start},{transform:'none'}],
      {duration:225, easing:'cubic-bezier(.22,1.35,.46,1)'})
  }
  card.addEventListener('pointerdown', e => {
    if (!canReview() || !e.isPrimary || e.button !== 0 ||
        e.target.closest('input,button,a,#player') || drag) return
    for (const animation of card.getAnimations()) animation.cancel()
    drag = {id:e.pointerId, x:e.clientX, y:e.clientY, dx:0, dy:0, origin:current,
            limit:clip(card.offsetWidth*.24, 64, 155)}
    card.setPointerCapture(e.pointerId)
  })
  card.addEventListener('pointermove', e => {
    if (!drag || drag.id !== e.pointerId) return
    const dx = e.clientX-drag.x, dy = e.clientY-drag.y
    if (!drag.dx && Math.max(Math.abs(dx),Math.abs(dy)) < 7) return
    if (Math.abs(dy) > Math.abs(dx)*1.25 && !drag.dx) { resetCard(); return }
    drag.dx = dx
    drag.dy = dy
    card.classList.add('dragging')
    // Reserve enough of a narrow screen for the stamp. The vote follows
    // finger displacement even while the visible card resists a long swipe.
    const narrow = innerWidth <= 800
    const turn = noMotion.matches ? 0 : clip(dx/drag.limit*(narrow ? 2.4 : 4),-8,8)
    const slide = narrow ? dx/(1+Math.abs(dx)/210) : dx
    card.style.transform = 'translate(' + slide + 'px,' + clip(dy*.27,-45,45) + 'px) rotate(' + turn + 'deg)'
    stamp(dx,Math.min(1,Math.abs(dx)/drag.limit))
  })
  card.addEventListener('pointerup', e => {
    if (!drag || drag.id !== e.pointerId) return
    const {dx,dy,limit,origin} = drag
    drag = null
    if (Math.abs(dx) >= limit && Math.abs(dx) > Math.abs(dy)*1.15 && origin === current) {
      decision(dx > 0 ? 'approved' : 'ditched')
    } else snapBack()
  })
  for (const name of ['pointercancel','lostpointercapture']) {
    card.addEventListener(name, e => { if (drag?.id === e.pointerId) snapBack() })
  }
  addEventListener('blur', () => { if (drag) snapBack() })

  // Modal contents use text nodes throughout, including notes from an import.
  function element(tag, text, cls) {
    const n = document.createElement(tag)
    if (text !== undefined) n.textContent = text
    if (cls) n.className = cls
    return n
  }
  const modal = $('modal'), body = $('modalBody')
  function open(title, wide = false) {
    if (drag) snapBack()
    stopAudio()
    toast('',0)
    $('modalTitle').textContent = title
    modal.classList.toggle('wide', wide)
    body.replaceChildren()
    if (!modal.open) modal.showModal()
    modal.scrollTop = 0
  }
  function close() { modal.close() }
  $('close').onclick = close
  modal.addEventListener('click',e => {
    const r = modal.getBoundingClientRect()
    if (e.target === modal && (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom)) close()
  })
  function button(text, fn, cls, glyph) {
    const b = element('button',text,cls)
    if (glyph) {
      const svg = $('help').querySelector('svg').cloneNode(true)
      icon(svg,glyph)
      b.prepend(svg)
    }
    b.onclick = fn
    return b
  }
  const p = text => element('p', text)
  const h = text => element('h3', text)
  function portrait(a) {
    const i = element('img')
    i.src = 'media/heads/' + a.art + '.webp'
    i.alt = ''
    return i
  }
  function choose(title, kind, options) {
    if (busy) return
    open(title)
    const menu = element('div', undefined, 'menu')
    for (const [key,text,actor] of options) {
      if (kind === 'status' && key === 'sampler') menu.append(h('Unreviewed groups'))
      const count = takes.filter(t => matches(t,{...filters,[kind]:key})).length
      const item = button('', () => {
        close()
        select({[kind]:key})
      })
      const span = element('span',text)
      if (kind === 'status' && key === 'undertide') span.append(element('small','Dry / inside / outside · all decisions'))
      if (kind === 'status' && key === 'sampler') span.append(element('small','One take per voice in reel order'))
      if (actor) {
        item.append(portrait(actor))
        span.append(element('small',actor.role+' · '+actor.voice))
      }
      item.append(span,element('em',num(count)))
      item.setAttribute('aria-pressed',key === filters[kind])
      menu.append(item)
    }
    body.append(menu)
  }
  $('castFilter').onclick = () => choose('Voice','cast',[
    ['all','All voices'],...['Raider','Militia'].flatMap(group => [
      [group,groupName(group)],...actors.filter(a => a.group === group).map(a => [a.key,a.name,a])
    ])
  ])
  $('sceneFilter').onclick = () => choose('Situation','scene',[['all','All situations'],...Object.entries(scenes)])
  $('statusFilter').onclick = () => choose('Review status','status',Object.entries(statuses))
  function find() {
    if (busy) return
    open('Find a line',true)
    const search = element('input')
    search.type = 'search'
    search.placeholder = 'Search the whole cast, dialogue, take IDs or notes'
    search.setAttribute('aria-label','Search all recordings')
    const results = element('div',undefined,'menu'), count = element('p')
    body.append(search,count,results)
    function update() {
      const query = search.value.toLowerCase().trim().split(/\s+/)
      const hits = takes.filter(t => {
        const a = speaker(t)
        const text = [t.id,t.words,t.direction,t.check,a.name,a.role,a.voice,scenes[t.scene],get(t).note].join(' ').toLowerCase()
        return query.every(s => text.includes(s))
      })
      results.replaceChildren()
      count.textContent = num(hits.length) + (hits.length === 1 ? ' match' : ' matches') + (hits.length > 60 ? ' · Showing the first 60' : '')
      for (const t of hits.slice(0,60)) {
        const a = speaker(t), item = button('', () => {
          close()
          if (matches(t)) select(filters,t.id)
          else select({cast:'all',scene:'all',status:'all'},t.id)
        })
        const span = element('span',t.words)
        span.append(element('small',actorName(a) + ' · ' + scenes[t.scene] + ' · ' + statuses[get(t).verdict]))
        item.append(portrait(a),span)
        results.append(item)
      }
      modal.scrollTop = 0
    }
    search.oninput = update
    search.onkeydown = e => { if (e.key === 'Enter') { e.preventDefault(); results.firstChild?.click() } }
    update()
    search.focus()
  }
  $('search').onclick = find
  $('bio').onclick = () => {
    if (!current || busy) return
    const a = speaker(current), row = element('div',undefined,'dossier')
    open(a.name,true)
    const who = element('div')
    who.append(element('strong',a.role),element('small',a.group+' · '+a.voice+' · '+a.filter))
    row.append(portrait(a),who)
    body.append(row,h('Background'),p(a.bio),h('Voice direction'),p(a.style),
      button('Review this voice', () => {
        close()
        select({cast:a.key,scene:'all',status:filters.status},current.id)
      },'modalAction','profile'))
  }


  function note() {
    if (!current || busy) return
    const t = current, previous = get(t)
    open('Take notes')
    const box = element('textarea'), actions = element('div',undefined,'row')
    const name = element('label','Retake notes')
    name.htmlFor = box.id = 'memo'
    box.value = previous.note
    box.rows = 4
    box.maxLength = 500
    box.placeholder = 'What would you change about this delivery?'
    function commit(clear) {
      if (get(t).at !== previous.at) {
        body.append(p('This take changed in another tab. Copy your note and reopen it to see the latest version.'))
        return
      }
      const value = box.value.trim(), verdict = clear ? 'pending' : previous.verdict
      if (value !== previous.note || verdict !== previous.verdict) change(t,{verdict,note:value})
      close()
      rebuild()
      if (current === t) { drawNote(); drawStats(); persist() }
      else present()
    }
    box.addEventListener('keydown', e => {
      if ((e.metaKey || e.ctrlKey) && e.key === 'Enter') commit(false)
    })
    const identity = h(t.id + ' · ' + speaker(t).voice + (t.pilot ? ' · Pilot' : ''))
    body.append(identity,element('blockquote','“'+t.words+'”'))
    if (t.check) body.append(h('Listen again'),p(t.check))
    if (previous.verdict !== 'pending') actions.append(button('Return to queue', () => commit(true),'border'))
    actions.append(button('Save note',() => commit(false),'bright','check'))
    body.append(name,box,actions)
    box.focus()
  }
  $('note').onclick = note
  $('check').onclick = note
  function rows() {
    return takes.map(t => {
      const a = speaker(t)
      return {id:t.id, ...get(t), voice:a.name, role:a.role, actor:a.voice,
        situation:scenes[t.scene], line:t.words, check:t.check || ''}
    })
  }
  function download(name, mime, data) {
    const a = document.createElement('a')
    a.href = URL.createObjectURL(new Blob([data],{type:mime}))
    a.download = 'Dead Current - ' + name
    document.body.append(a)
    a.click()
    a.remove()
    setTimeout(() => URL.revokeObjectURL(a.href), 15000)
  }
  function csv(data) {
    // CSVs can be opened in a spreadsheet. Never interpret a note as a formula.
    function quote(s) {
      let field = String(s ?? '')
      if (/^\s*[=+\-@]/.test(field)) field = "'" + field
      return '"' + field.replace(/"/g,'""') + '"'
    }
    const cols = ['id','verdict','note','voice','role','actor','situation','line','check','hash']
    return '\ufeff' + [cols.join(','),...data.map(r => cols.map(k => quote(r[k])).join(','))].join('\r\n')+'\r\n'
  }
  function backup() {
    return {format,edition,exported:new Date().toISOString(),summary:totals(),
            cursor:current?.id,filters:{...filters},decisions:rows()}
  }
  async function importFile(file) {
    try {
      if (!file || file.size > 6*1024*1024) throw Error()
      const data = JSON.parse(await file.text())
      if (data?.format !== format || !Array.isArray(data.decisions) || !data.decisions.length) throw Error()
      const updates = [], seen = new Set()
      let unmatched = 0
      for (const row of data.decisions) {
        if (!row || typeof row.id !== 'string' || seen.has(row.id)) throw Error()
        seen.add(row.id)
        const t = byID.get(row.id)
        if (!t || t.hash !== row.hash) { unmatched++; continue }
        if (row.verdict === 'pending' && !row.note && row.at === 0) continue
        if (!validRecord(row,t)) throw Error()
        if (row.at > get(t).at) updates.push([t, {hash:t.hash,verdict:row.verdict,note:row.note,at:row.at}])
      }
      open('Restore a backup')
      body.append(p(num(updates.length) + ' newer decisions or notes match these recordings. ' +
        (unmatched ? num(unmatched) + ' unknown or changed recordings will be skipped. ' : '') +
        'Existing decisions with a later timestamp stay in place.'))
      const resume = checkFilters(data.filters) && byID.has(data.cursor)
      if (updates.length || resume) {
        body.append(button(updates.length ? 'Restore matching decisions' : 'Resume saved position', () => {
          for (const [t,record] of updates) {
            if (record.at > get(t).at) store(t, record, false)
          }
          const replaced = new Set(updates.map(([t]) => t.id))
          history = history.filter(h => !replaced.has(h.id))
          close()
          if (resume) select(data.filters,data.cursor)
          else { rebuild(); present() }
          toast(num(updates.length) + ' changes restored.')
        },'bright','import'))
      }
    } catch {
      open('Could not restore')
      body.append(p('Choose a JSON backup exported from Voice Review. Nothing was changed.'))
    }
  }
  function showFiles() {
    if (busy) return
    open('Decisions & backup')
    const counts = totals(), day = new Date().toISOString().slice(0,10)
    const file = element('input')
    file.type = 'file'
    file.accept = '.json,application/json'
    file.hidden = true
    file.onchange = () => { if (file.files[0]) importFile(file.files[0]) }
    body.append(h(num(counts.done)+' of '+num(takes.length)+' reviewed'),
      p(num(counts.approved)+' approved · '+num(counts.ditched)+' ditched · '+num(counts.pending)+' unreviewed'),
      p(volatile ? 'This browser could not save your changes. Export before leaving.' :
        'Decisions stay in this browser. Save a backup before moving the deck or changing browsers.'),
      button('Save complete backup · JSON',() => {
        download('Voice decisions '+day+'.json','application/json',JSON.stringify(backup(),null,2))
      },'modalAction','save'),
      button('Export all decisions · CSV',() => {
        download('All voices '+day+'.csv','text/csv;charset=utf-8',csv(rows()))
      },'modalAction','save'))
    const retakes = button('Export retakes · CSV ('+num(counts.ditched)+')', () => {
      download('Retakes '+day+'.csv','text/csv;charset=utf-8',csv(rows().filter(r => r.verdict === 'ditched')))
    },'modalAction','save')
    retakes.disabled = !counts.ditched
    body.append(retakes,element('hr'),file,
      button('Import a JSON backup', () => file.click(),'modalAction','import'),
      h('Original recordings are safe'),p('Ditch flags a take for replacement. No audio is deleted, uploaded or published.'))
  }
  $('export').onclick = showFiles
  function help() {
    if (busy) return
    open('Review controls')
    const keys = element('div',undefined,'keys')
    for (const [action,key] of [
        ['Approve','→'],['Ditch','←'],['Play / pause','Space'],['Replay','R'],
        ['Skip for now','↓'],['Undo decision or note','Z'],['Dry / gear','F'],['Notes','N'],
        ['Find a line','/'],['Export or restore','E'],['Show controls','?'],['Close panel','Esc']]) {
      const item = element('div')
      item.append(element('kbd',key))
      keys.append(element('span',action),item)
    }
    if (rooms) {
      const k = element('div')
      k.append(element('kbd','G'))
      keys.append(element('span','Room / gear'),k)
    }
    body.append(p('Press Play to start. Swipe the card right to approve or left to ditch. Skip circles back without a decision. Ditch keeps the recording.'),keys,
      h('Compare voices'),p('Pick a situation to hear the same cue across the cast. Dry plays the mastered recording. The gear mix uses the character’s actual in-game filter. Select the waveform to seek.'),
      h('Resume'),p('Your place and notes are stored in this browser. Export a JSON backup to move them.'))
    if (statuses.undertide) body.append(h('Undertide screams'),p('Select Undertide screams in the review filter. F compares dry and inside the mouth. G switches between the captive and a listener five metres away. One vote covers the same recording in all three mixes.'))
    if (rooms) body.append(h('Room · Relay 09'),p('Use headphones. The speaker is 2.8 metres ahead and to your right in Relay 09. The game mixer adds their equipment, distance, early reflections and room decay.'))
  }
  $('help').onclick = help
  document.addEventListener('keydown',e => {
    if (modal.open || e.altKey || e.repeat || busy || drag || e.isComposing) return
    if ((e.metaKey || e.ctrlKey) && (e.key.toLowerCase() !== 'z' || e.shiftKey)) return
    if (e.target.matches('input') && e.key.startsWith('Arrow')) return
    // A keyboard-focused button must retain its native Space/Enter activation.
    const cmd = e.key.toLowerCase()
    if (cmd === ' ' && e.target.matches('button:focus-visible') && keyboardFocus) return
    const keys = {
      arrowleft:() => decision('ditched'), arrowright:() => decision('approved'),
      arrowdown:skip, arrowup:undo, z:undo, ' ':togglePlay, r:() => play(true),
      f:() => { if (current) switchMix(settings.mix === 'gear' ? 'dry' : 'gear') },
      g:() => { if (rooms && current) switchMix(settings.mix === 'room' ? 'gear' : 'room') },
      n:note, '/':find, e:showFiles, '?':help
    }
    if (Object.hasOwn(keys,cmd)) {
      e.preventDefault()
      keys[cmd]()
    }
  })
  let keyboardFocus = false
  document.addEventListener('keydown',e => { if (e.key === 'Tab') keyboardFocus = true })
  document.addEventListener('pointerdown',() => { keyboardFocus = false })
  window.addEventListener('pagehide',stopAudio)
  if (location.hash === '#undertide' && statuses.undertide) {
    Object.assign(filters,{cast:'all',scene:'all',status:'undertide'})
    settings.mix='gear'
  }
  rebuild()
  present()
})()
