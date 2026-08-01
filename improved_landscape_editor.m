function terrain_editor_gui()
    % TERRAIN_EDITOR_GUI  Редактор ландшафта на основе слоёв
    %   - Слои с маской, высотой, стилем и индивидуальной сигмой.
    %   - Авто-σ: σ = σ_base * (1 + k * max|ΔH|) (при включённом флаге).
    %   - Отдельная маска «Проход» для подавления гор на перепадах.
    %   - Генерация TGA с фоновым шумом стилей и склоновыми отрогами.

    % ---------- константы ----------
    MINIMAP_SIZE  = 256;
    MAP_SIZES     = [16,32,48,64,80,96,112,128];
    BASE_MAP_SIZE = 64;
    MAX_HEIGHT    = 8000;
    BRUSH_RADIUS  = 8;

    % стили рельефа (без 'pass')
    styles = {...
        'Горы',    'mountain', [0.7 0.5 0.1];
        'Холмы',   'hill',     [0.9 0.8 0.3];
        'Равнина', 'plain',    [0.5 0.8 0.3];
        'Низина',  'basin',    [0.2 0.2 0.6];
        };
    styleNames   = styles(:,1);
    styleIds     = styles(:,2);
    styleColors  = cat(1, styles{:,3});

    % ---------- данные ----------
    layers = struct('mask', {}, 'height', {}, 'style', {}, 'name', {}, 'color', {}, ...
                    'autoSigma', {}, 'sigma', {});
    % слой по умолчанию с авто-сигмой и sigma = 45 (база)
    defaultLayer = struct(...
        'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
        'height', 0.5, ...
        'style', 'plain', ...
        'name', 'Равнина', ...
        'color', styleColors(3,:), ...
        'autoSigma', true, ...
        'sigma', 45);
    layers(end+1) = defaultLayer;
    currentLayer = 1;

    % маска прохода (отдельная)
    passMask = false(MINIMAP_SIZE, MINIMAP_SIZE);

    % режим рисования: 'layer' или 'pass'
    drawMode = 'layer';
    paintMode = 'paint';

    % ---------- фигура ----------
    fig = figure('Name','Редактор ландшафта (слои)','NumberTitle','off',...
                 'Position',[50,40,1100,740],...
                 'MenuBar','none','ToolBar','none',...
                 'CloseRequestFcn',@closeFig);

    toolPanel = uipanel('Parent',fig,'Units','pixels',...
                        'Position',[640,30,440,670],...
                        'Title','Инструменты','FontSize',10);

    ax = axes('Parent',fig,'Units','pixels','Position',[30,40,580,580]);
    imH = image(ax, zeros(MINIMAP_SIZE, MINIMAP_SIZE, 3));
    axis(ax,'equal','tight'); title(ax,'Мини‑карта');
    set(ax,'XTick',[],'YTick',[]);

    theta = linspace(0,2*pi,200);
    CENTER = MINIMAP_SIZE/2;
    hold(ax,'on');
    circleH = plot(ax, CENTER + CENTER*cos(theta), CENTER + CENTER*sin(theta), ...
                   'Color',[1 1 1 0.6],'LineWidth',1.5,'LineStyle','--');

    % ---------- элементы управления ----------
    yPos = 640;

    % размер карты
    mapSizePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
        'String',cellstr(num2str(MAP_SIZES')),...
        'Value',4,...
        'Position',[10, yPos-20, 80, 22],...
        'Callback',@(~,~) updateCircle());
    updateCircle();

    % список слоёв
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Слои:','FontSize',10,'FontWeight','bold',...
        'Position',[10, yPos-50, 100,20]);
    layerListbox = uicontrol('Parent',toolPanel,'Style','listbox',...
        'String',{layers.name},'Value',1,...
        'Position',[10, yPos-250, 180, 190],...
        'Callback',@onSelectLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Добавить','Position',[10, yPos-275, 60,25],...
        'Callback',@addLayer);
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Удалить','Position',[75, yPos-275, 60,25],...
        'Callback',@deleteLayer);

    % свойства активного слоя
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Высота (0-1):','Position',[10, yPos-300, 100,15]);
    heightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','0.5','Position',[10, yPos-320, 80,25],...
        'Callback',@onHeightChange);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Стиль:','Position',[10, yPos-345, 80,15]);
    stylePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
        'String',styleNames,'Value',3,...
        'Position',[10, yPos-365, 80,22],...
        'Callback',@onStyleChange);

    % индивидуальная сигма и авто
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','σ слоя:','Position',[10, yPos-390, 80,15]);
    sigmaLayerEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','45',...
        'Position',[10, yPos-410, 60,25],...
        'Callback',@onLayerSigmaChange);
    autoSigmaCheck = uicontrol('Parent',toolPanel,'Style','checkbox',...
        'String','Авто-σ','Value',1,...
        'Position',[80, yPos-410, 80,20],...
        'Callback',@onAutoSigmaToggle);

    % переключатель режима кисти
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Режим кисти:','FontWeight','bold',...
        'Position',[200, yPos-100, 100,15]);
    modeGroup = uibuttongroup('Parent',toolPanel,'Units','pixels',...
        'Position',[200, yPos-155, 150, 50],...
        'SelectionChangedFcn',@onModeChanged);
    layerRadio = uicontrol(modeGroup,'Style','radiobutton',...
        'String','Слой','Position',[5,25,60,20],'Value',1);
    passRadio  = uicontrol(modeGroup,'Style','radiobutton',...
        'String','Проход','Position',[70,25,70,20]);

    % инструменты рисования (общие для слоя и прохода)
    paintToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
        'String','Кисть','Value',1,...
        'Position',[200, yPos-180, 70,25],...
        'Callback',@(src,~) setPaintMode(src,'paint'));
    eraseToggle = uicontrol('Parent',toolPanel,'Style','togglebutton',...
        'String','Ластик','Value',0,...
        'Position',[275, yPos-180, 70,25],...
        'Callback',@(src,~) setPaintMode(src,'erase'));

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Радиус:','Position',[200, yPos-210, 80,15]);
    radiusEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String',num2str(BRUSH_RADIUS),...
        'Position',[200, yPos-230, 70,25],...
        'Callback',@(src,~) updateRadius(src));

    % глобальные параметры генерации
    uicontrol('Parent',toolPanel,'Style','text',...
        'String','σ базовая:','Position',[200, yPos-260, 100,15]);
    sigmaBaseEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','45',...
        'Position',[200, yPos-280, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Чувств. k:','Position',[200, yPos-305, 100,15]);
    kSensEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','0.5',...
        'Position',[200, yPos-325, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Сила гор. перехода:','Position',[200, yPos-350, 120,15]);
    ridgeStrengthEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String','1.0',...
        'Position',[200, yPos-370, 70,25]);

    uicontrol('Parent',toolPanel,'Style','text',...
        'String','Max Height (м):','Position',[200, yPos-395, 100,15]);
    maxHeightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
        'String',num2str(MAX_HEIGHT),...
        'Position',[200, yPos-415, 70,25]);

    % кнопки действий
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Сгенерировать TGA',...
        'Position',[200, yPos-460, 150,30],...
        'BackgroundColor',[0.7,1,0.7],...
        'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить всё',...
        'Position',[200, yPos-500, 70,30],...
        'BackgroundColor',[1,0.8,0.8],...
        'Callback',@(~,~) clearAll());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
        'String','Очистить проход',...
        'Position',[280, yPos-500, 100,30],...
        'BackgroundColor',[0.8,0.9,1],...
        'Callback',@(~,~) clearPassMask());

    % ---------- инициализация ----------
    updateMinimapDisplay();
    updateLayerUI();

    set(fig,'WindowButtonDownFcn',@startDraw);
    set(fig,'WindowButtonUpFcn',@stopDraw);
    drawing = false;

    % ========== вложенные функции ==========

    function updateLayerUI()
        set(layerListbox,'String',{layers.name},'Value',currentLayer);
        set(heightEdit,'String',num2str(layers(currentLayer).height));
        styleIdx = find(strcmp(styleIds, layers(currentLayer).style));
        if isempty(styleIdx), styleIdx = 3; end
        set(stylePopup,'Value',styleIdx);
        set(autoSigmaCheck,'Value',layers(currentLayer).autoSigma);
        set(sigmaLayerEdit,'String',num2str(layers(currentLayer).sigma));
        % если авто включено, поле сигмы делаем нередактируемым
        if layers(currentLayer).autoSigma
            set(sigmaLayerEdit,'Enable','off');
        else
            set(sigmaLayerEdit,'Enable','on');
        end
    end

    function onSelectLayer(~,~)
        currentLayer = get(layerListbox,'Value');
        if currentLayer > numel(layers)
            currentLayer = numel(layers);
            set(layerListbox,'Value',currentLayer);
        end
        updateLayerUI();
        updateMinimapDisplay();
    end

    function addLayer(~,~)
        newName = sprintf('Слой %d', numel(layers)+1);
        newLayer = struct(...
            'mask', false(MINIMAP_SIZE, MINIMAP_SIZE), ...
            'height', 0.5, ...
            'style', 'plain', ...
            'name', newName, ...
            'color', styleColors(3,:), ...
            'autoSigma', true, ...
            'sigma', str2double(get(sigmaBaseEdit,'String'))); % начальная сигма = базовая
        layers(end+1) = newLayer;
        currentLayer = numel(layers);
        updateLayerUI();
        updateMinimapDisplay();
    end

    function deleteLayer(~,~)
        if numel(layers) <= 1
            errordlg('Должен остаться хотя бы один слой.','Ошибка');
            return;
        end
        layers(currentLayer) = [];
        if currentLayer > numel(layers)
            currentLayer = numel(layers);
        end
        updateLayerUI();
        updateMinimapDisplay();
    end

    function onHeightChange(src,~)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>=0 && val<=1
            layers(currentLayer).height = val;
        else
            set(src,'String',num2str(layers(currentLayer).height));
        end
        updateMinimapDisplay();
    end

    function onStyleChange(src,~)
        idx = get(src,'Value');
        layers(currentLayer).style = styleIds{idx};
        layers(currentLayer).color = styleColors(idx,:);
        updateMinimapDisplay();
    end

    function onAutoSigmaToggle(src,~)
        layers(currentLayer).autoSigma = get(src,'Value');
        if layers(currentLayer).autoSigma
            set(sigmaLayerEdit,'Enable','off');
        else
            set(sigmaLayerEdit,'Enable','on');
        end
        % пересчитаем сигму, если авто (пока просто оставим значение)
    end

    function onLayerSigmaChange(src,~)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0
            layers(currentLayer).sigma = val;
        else
            set(src,'String',num2str(layers(currentLayer).sigma));
        end
    end

    function onModeChanged(~,event)
        if strcmp(event.NewValue.String,'Слой')
            drawMode = 'layer';
        else
            drawMode = 'pass';
        end
        updateMinimapDisplay();
    end

    function setPaintMode(src, mode)
        paintMode = mode;
        set(paintToggle,'Value',strcmp(mode,'paint'));
        set(eraseToggle,'Value',strcmp(mode,'erase'));
    end

    function updateRadius(src)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0
            BRUSH_RADIUS = round(val);
        else
            set(src,'String',num2str(BRUSH_RADIUS));
        end
    end

    function clearAll()
        for i = 1:numel(layers)
            layers(i).mask(:) = false;
        end
        passMask(:) = false;
        updateMinimapDisplay();
    end

    function clearPassMask()
        passMask(:) = false;
        updateMinimapDisplay();
    end

    function updateCircle()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        r = (mapSize / (mapSize + 32)) * (MINIMAP_SIZE/2);
        set(circleH,'XData', CENTER + r*cos(theta), ...
                    'YData', CENTER + r*sin(theta));
    end

    function updateMinimapDisplay()
        baseColor = [0.15 0.15 0.15];
        img = repmat(reshape(baseColor,1,1,3), MINIMAP_SIZE, MINIMAP_SIZE, 1);
        % рисуем слои
        for i = 1:numel(layers)
            alpha = 0.4;
            if i == currentLayer && strcmp(drawMode,'layer')
                alpha = 1.0;
            end
            mask = layers(i).mask;
            col = layers(i).color;
            for c = 1:3
                chan = img(:,:,c);
                chan(mask) = (1-alpha)*chan(mask) + alpha*col(c);
                img(:,:,c) = chan;
            end
        end
        % рисуем маску прохода голубым, если режим 'pass' – непрозрачнее
        passAlpha = 0.35;
        if strcmp(drawMode,'pass')
            passAlpha = 0.75;
        end
        if any(passMask(:))
            passColor = [0.3 0.7 1.0];
            for c = 1:3
                chan = img(:,:,c);
                chan(passMask) = (1-passAlpha)*chan(passMask) + passAlpha*passColor(c);
                img(:,:,c) = chan;
            end
        end
        set(imH,'CData',img);
    end

    function startDraw(~,~)
        if ~isMouseInAxes(), return; end
        drawing = true;
        set(fig,'WindowButtonMotionFcn',@drawBrush);
        drawBrush();
    end

    function stopDraw(~,~)
        drawing = false;
        set(fig,'WindowButtonMotionFcn',[]);
    end

    function drawBrush(~,~)
        if ~drawing, return; end
        cp = get(ax,'CurrentPoint');
        x = round(cp(1,1)); y = round(cp(1,2));
        if x<1 || x>MINIMAP_SIZE || y<1 || y>MINIMAP_SIZE, return; end
        [xx,yy] = meshgrid(1:MINIMAP_SIZE,1:MINIMAP_SIZE);
        dist = sqrt((xx-x).^2 + (yy-y).^2);
        brush = dist <= BRUSH_RADIUS;

        if strcmp(drawMode,'layer')
            if strcmp(paintMode,'paint')
                layers(currentLayer).mask(brush) = true;
                for i = 1:numel(layers)
                    if i ~= currentLayer
                        layers(i).mask(brush) = false;
                    end
                end
            else
                layers(currentLayer).mask(brush) = false;
            end
        else % режим прохода
            if strcmp(paintMode,'paint')
                passMask(brush) = true;
            else
                passMask(brush) = false;
            end
        end
        updateMinimapDisplay();
    end

    function res = isMouseInAxes()
        pos = get(ax,'CurrentPoint');
        x = pos(1,1); y = pos(1,2);
        xl = get(ax,'XLim'); yl = get(ax,'YLim');
        res = (x>=xl(1) && x<=xl(2) && y>=yl(1) && y<=yl(2));
    end

    % ========== ГЕНЕРАЦИЯ TGA ==========
    function generateTGA()
        idx = get(mapSizePopup,'Value');
        mapSize = MAP_SIZES(idx);
        maxH = str2double(get(maxHeightEdit,'String'));
        if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end

        targaSize = round(256 * (mapSize/16 + 2));
        if targaSize < 1
            errordlg('Размер карты слишком мал.','Ошибка'); return;
        end

        sigmaBase = str2double(get(sigmaBaseEdit,'String'));
        if isnan(sigmaBase) || sigmaBase <= 0, sigmaBase = 12; end
        kSens = str2double(get(kSensEdit,'String'));
        if isnan(kSens) || kSens < 0, kSens = 0; end
        ridgeStrength = str2double(get(ridgeStrengthEdit,'String'));
        if isnan(ridgeStrength), ridgeStrength = 1; end
        ridgeStrength = max(0, min(1, ridgeStrength));

        hWait = waitbar(0, 'Генерация ландшафта...', 'Name', 'Генератор');

        % ---------- 1. Вычисление сигм для каждого слоя ----------
        numLayers = numel(layers);
        sigmaLayers = zeros(1, numLayers);
        heights = [layers.height];
        for i = 1:numLayers
            if layers(i).autoSigma
                diffs = abs(heights(i) - heights);
                diffs(i) = -inf;
                maxDiff = max(diffs);
                sigmaLayers(i) = sigmaBase * (1 + kSens * maxDiff);
            else
                sigmaLayers(i) = layers(i).sigma;
            end
        end

        % ---------- 2. Размытые маски и базовая высота ----------
        waitbar(0.1, hWait, 'Размытие масок...');
        maskBlurred = cell(numLayers,1);
        sumW = zeros(targaSize, targaSize);
        for i = 1:numLayers
            raw = double(layers(i).mask);
            rawBig = imresize(raw, [targaSize, targaSize], 'bilinear');
            maskBlurred{i} = imgaussfilt(rawBig, sigmaLayers(i));
            sumW = sumW + maskBlurred{i};
        end
        sumW = max(sumW, 1e-8);

        baseHeight = zeros(targaSize, targaSize);
        for i = 1:numLayers
            baseHeight = baseHeight + maskBlurred{i} * layers(i).height;
        end
        baseHeight = baseHeight ./ sumW;

        % ---------- 3. Веса стилей ----------
        waitbar(0.3, hWait, 'Веса стилей...');
        plainWeight = zeros(targaSize, targaSize);
        hillWeight  = zeros(targaSize, targaSize);
        mountWeight = zeros(targaSize, targaSize);
        basinWeight = zeros(targaSize, targaSize);
        for i = 1:numLayers
            w = maskBlurred{i} ./ sumW;
            switch layers(i).style
                case 'plain',  plainWeight = plainWeight + w;
                case 'hill',   hillWeight  = hillWeight + w;
                case 'mountain',mountWeight = mountWeight + w;
                case 'basin',  basinWeight = basinWeight + w;
            end
        end

        % ---------- 4. Фоновые шумы стилей ----------
        waitbar(0.4, hWait, 'Шум стилей...');
        plainNoise = generateFbmNoise(targaSize, 30, 3, 5) * 0.02;
        hillNoise  = generateFbmNoise(targaSize, 25, 4, 8) * 0.06;
        ridgeSigma0 = 45 * (mapSize / BASE_MAP_SIZE);
        ridgeWarp   = 10 * (mapSize / BASE_MAP_SIZE);
        mountainNoise = zeros(targaSize, targaSize);
        for d = 1:5
            angle = rand() * pi;
            mountainNoise = mountainNoise + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0, ridgeWarp, 4, angle);
        end
        mountainNoise = mountainNoise / (max(abs(mountainNoise(:)))+1e-8) * 0.12;
        basinNoise = -generateFbmNoise(targaSize, 35, 3, 6) * 0.04;

        styleNoise = plainNoise .* plainWeight ...
                   + hillNoise  .* hillWeight ...
                   + mountainNoise .* mountWeight ...
                   + basinNoise .* basinWeight;

        % ---------- 5. Маска прохода ----------
        waitbar(0.5, hWait, 'Маска прохода...');
        passRaw = double(passMask);
        passBig = imresize(passRaw, [targaSize, targaSize], 'bilinear');
        passBlurred = imgaussfilt(passBig, sigmaBase); % используем базовую сигму
        passBlurred = min(passBlurred, 1);

        % ---------- 6. Склоновый шум ----------
        waitbar(0.6, hWait, 'Склоновый шум...');
        [gx, gy] = gradient(baseHeight);
        slope = sqrt(gx.^2 + gy.^2);
        slope = slope / (max(slope(:)) + 1e-8);

        slopeRidge = zeros(targaSize, targaSize);
        for d = 1:4
            angle = rand() * pi;
            slopeRidge = slopeRidge + generateDirectionalRidgeNoise(targaSize, ...
                ridgeSigma0*0.8, ridgeWarp*0.8, 3, angle);
        end
        slopeRidge = slopeRidge / (max(abs(slopeRidge(:)))+1e-8);
        slopeNoise = slopeRidge .* slope * 0.25 * ridgeStrength;
        slopeNoise = slopeNoise .* (1 - passBlurred);  % подавление в проходах

        % ---------- 7. Сборка ----------
        waitbar(0.8, hWait, 'Сборка...');
        finalHeight = baseHeight + styleNoise + slopeNoise;
        finalHeight = max(0, min(1, finalHeight));
        finalHeight = imgaussfilt(finalHeight, 0.4);

        waitbar(0.95, hWait, 'Сохранение...');
        gray = uint8(finalHeight * 255);
        rgba = cat(3, gray, gray, gray, 255*ones(size(gray),'uint8'));

        waitbar(1, hWait, 'Готово');
        pause(0.2);
        close(hWait);

        [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
        if isequal(file,0), return; end
        write_tga32(fullfile(path, file), rgba);
        msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
               targaSize, targaSize, mapSize, maxH), 'Успех');
    end

    % ========== генераторы шума ==========
    function noise = generateDirectionalRidgeNoise(sz, sigma0, warpAmp, octaves, angle)
        noise = zeros(sz, sz);
        for oct = 1:octaves
            raw = randn(sz, sz);
            sigma = sigma0 / oct;
            [dx, dy] = meshgrid(-2*ceil(sigma):2*ceil(sigma), -2*ceil(sigma):2*ceil(sigma));
            xr = dx*cos(angle) - dy*sin(angle);
            yr = dx*sin(angle) + dy*cos(angle);
            kernel = exp(-(xr.^2)/(2*(sigma*2)^2) - (yr.^2)/(2*sigma^2));
            kernel = kernel / sum(kernel(:));
            filtered = conv2(raw, kernel, 'same');
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(1:sz, 1:sz);
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = abs(noise);
    end

    function noise = generateFbmNoise(sz, sigma0, octaves, warpAmp)
        noise = zeros(sz, sz);
        for oct = 1:octaves
            raw = randn(sz, sz);
            sigma = sigma0 / oct;
            filtered = imgaussfilt(raw, sigma);
            noise = noise + filtered * (0.5^(oct-1));
        end
        if warpAmp > 0
            dx = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            dy = imgaussfilt(randn(sz,sz), sigma0/2) * warpAmp;
            [X, Y] = meshgrid(1:sz, 1:sz);
            Xw = X + dx; Yw = Y + dy;
            noise = interp2(X, Y, noise, Xw, Yw, 'cubic', 0);
        end
        noise = noise / (max(abs(noise(:))) + 1e-8);
    end

    function closeFig(~,~)
        delete(fig);
    end
end

% ========== Запись TGA ==========
function write_tga32(filename, rgba)
    [height, width, ~] = size(rgba);
    header = zeros(1,18,'uint8');
    header(2) = 0;
    header(3) = 2;
    wb = typecast(uint16(width),'uint8');
    hb = typecast(uint16(height),'uint8');
    header(13) = wb(1); header(14) = wb(2);
    header(15) = hb(1); header(16) = hb(2);
    header(17) = 32;
    header(18) = 8;

    data = zeros(width*height*4, 1, 'uint8');
    idx = 1;
    for y = height:-1:1
        for x = 1:width
            data(idx)   = rgba(y,x,3);
            data(idx+1) = rgba(y,x,2);
            data(idx+2) = rgba(y,x,1);
            data(idx+3) = rgba(y,x,4);
            idx = idx + 4;
        end
    end
    fid = fopen(filename, 'w', 'l');
    if fid == -1, error('Cannot create file %s', filename); end
    fwrite(fid, header, 'uint8');
    fwrite(fid, data, 'uint8');
    fclose(fid);
end