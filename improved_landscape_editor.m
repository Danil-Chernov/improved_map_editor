function terrain_brush_gui()
    % TERRAIN_BRUSH_GUI  Генератор реалистичного ландшафта
    % Версия с отрогами гор и низин, продолжающимися в соседние зоны.

    MINIMAP_SIZE = 256;
    CENTER = MINIMAP_SIZE / 2;
    MAP_SIZES    = [16,32,48,64,80,96,112,128];
    BASE_MAP_SIZE = 64;
    MAX_HEIGHT   = 8000;
    BRUSH_RADIUS = 8;

    terrainTypes = {
        'Низина',  0.15, [0.2 0.2 0.6];
        'Равнина', 0.5,  [0.5 0.8 0.3];
        'Холмы',   0.7,  [0.9 0.8 0.3];
        'Горы',    0.95, [0.7 0.5 0.1]
    };
    currentTerrain = 2;

    miniMap = ones(MINIMAP_SIZE, MINIMAP_SIZE, 'uint8') * 2;
    miniMapRGB = zeros(MINIMAP_SIZE, MINIMAP_SIZE, 3);

    fig = figure('Name','Генератор ландшафта','NumberTitle','off',...
                 'Position',[200,150,800,600],...
                 'MenuBar','none','ToolBar','none',...
                 'CloseRequestFcn',@closeFig);

    toolPanel = uipanel('Parent',fig,'Units','pixels',...
                        'Position',[620,30,160,520],...
                        'Title','Инструменты','FontSize',10);

    ax = axes('Parent',fig,'Units','pixels','Position',[30,40,560,520]);
    imH = image(ax, miniMapRGB);
    axis(ax,'equal','tight'); title(ax,'Мини‑карта ландшафта');
    set(ax,'XTick',[],'YTick',[]);

    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Кисти:','FontSize',10,'FontWeight','bold',...
              'Position',[10,470,140,20]);
    for i = 1:size(terrainTypes,1)
        uicontrol('Parent',toolPanel,'Style','pushbutton',...
                  'String',terrainTypes{i,1},...
                  'Position',[10,430-(i-1)*35,140,30],...
                  'BackgroundColor',terrainTypes{i,3},...
                  'ForegroundColor','white','FontWeight','bold',...
                  'Callback',@(~,~) setTerrain(i));
    end

    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Радиус кисти:','Position',[10,250,140,20]);
    radiusEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                           'String',num2str(BRUSH_RADIUS),...
                           'Position',[10,225,140,25],...
                           'Callback',@(src,~) updateRadius(src));

    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Размер карты:','Position',[10,190,140,20]);
    mapSizePopup = uicontrol('Parent',toolPanel,'Style','popupmenu',...
                             'String',cellstr(num2str(MAP_SIZES')),...
                             'Value',4,...
                             'Position',[10,165,140,22], ...
                             'Callback', @(~,~) updateCircle());
    uicontrol('Parent',toolPanel,'Style','text',...
              'String','Max Height:','Position',[10,140,140,20]);
    maxHeightEdit = uicontrol('Parent',toolPanel,'Style','edit',...
                              'String',num2str(MAX_HEIGHT),...
                              'Position',[10,115,140,25]);

    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Сгенерировать TGA',...
              'Position',[10,70,140,30],...
              'BackgroundColor',[0.7,1,0.7],...
              'Callback',@(~,~) generateTGA());
    uicontrol('Parent',toolPanel,'Style','pushbutton',...
              'String','Очистить всё',...
              'Position',[10,35,140,30],...
              'BackgroundColor',[1,0.8,0.8],...
              'Callback',@(~,~) clearMiniMap());

    hold(ax, 'on');
    theta = linspace(0, 2*pi, 200);
    circleH = plot(ax, CENTER + (CENTER)*cos(theta), CENTER + (CENTER)*sin(theta), ...
                   'Color', [1, 1, 1, 0.6], 'LineWidth', 1.5, 'LineStyle', '--');
    updateCircle();

    % ---------- Внутренние функции ----------
    function setTerrain(idx)
        currentTerrain = idx;
    end

    function updateRadius(src)
        val = str2double(get(src,'String'));
        if ~isnan(val) && val>0, BRUSH_RADIUS = round(val); end
    end

    function clearMiniMap()
        miniMap(:) = 2;
        updateMiniMapRGB();
    end

    function updateMiniMapRGB()
        miniMapRGB(:) = 0;
        for t = 1:size(terrainTypes,1)
            mask = (miniMap == t);
            for c = 1:3
                tmp = miniMapRGB(:,:,c);
                tmp(mask) = terrainTypes{t,3}(c);
                miniMapRGB(:,:,c) = tmp;
            end
        end
        set(imH,'CData',miniMapRGB);
    end

    function updateCircle()
        newMapSize = MAP_SIZES(get(mapSizePopup, 'Value'));
        rMini = (newMapSize / (newMapSize + 32)) * (MINIMAP_SIZE/2);
        set(circleH, 'XData', CENTER + rMini*cos(theta), ...
                     'YData', CENTER + rMini*sin(theta));
    end

    set(fig,'WindowButtonDownFcn',@startDraw);
    set(fig,'WindowButtonUpFcn',@stopDraw);
    drawing = false;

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
        mask = dist <= BRUSH_RADIUS;
        miniMap(mask) = currentTerrain;
        for c = 1:3
            tmp = miniMapRGB(:,:,c);
            tmp(mask) = terrainTypes{currentTerrain,3}(c);
            miniMapRGB(:,:,c) = tmp;
        end
        set(imH,'CData',miniMapRGB);
    end

    function res = isMouseInAxes()
        pos = get(ax,'CurrentPoint');
        x = pos(1,1); y = pos(1,2);
        xl = get(ax,'XLim'); yl = get(ax,'YLim');
        res = (x>=xl(1) && x<=xl(2) && y>=yl(1) && y<=yl(2));
    end

    % ========== ГЕНЕРАЦИЯ TGA (с отрогами) ==========
    function generateTGA()
    idx = get(mapSizePopup,'Value');
    mapSize = MAP_SIZES(idx);
    maxH = str2double(get(maxHeightEdit,'String'));
    if isnan(maxH) || maxH<=0, maxH = MAX_HEIGHT; end

    targaSize = round(256 * (mapSize/16 + 2));
    if targaSize < 1
        errordlg('Размер карты слишком мал.','Ошибка'); return;
    end
    scaleFactor = mapSize / BASE_MAP_SIZE;

    % ---------- 1. Одна сильно размытая маска гор (форма горного массива) ----------
    % Берём бинарную маску гор с мини-карты, размываем с большой сигмой
    rawMount = double(miniMap == 4);
    % Сигма размытия в пикселях мини-карты (чем больше, тем плавнее гора)
    sigmaMountMini = 12;   % даёт широкий купол
    mountShapeMini = imgaussfilt(rawMount, sigmaMountMini);
    % Масштабируем до targaSize
    mountShape = imresize(mountShapeMini, [targaSize, targaSize], 'bicubic');
    % Нормируем, чтобы максимум был 1
    mountShape = mountShape / (max(mountShape(:)) + 1e-8);

    % Аналогично для низин (если нужно)
    rawBasin = double(miniMap == 1);
    sigmaBasinMini = 10;
    basinShapeMini = imgaussfilt(rawBasin, sigmaBasinMini);
    basinShape = imresize(basinShapeMini, [targaSize, targaSize], 'bicubic');
    basinShape = basinShape / (max(basinShape(:)) + 1e-8);

    % ---------- 2. Генерация направленного ridge-шума (единого для всей карты) ----------
    % Параметры шума
    ridgeSigma0 = 14 * scaleFactor;   % базовый масштаб хребтов
    ridgeWarp   = 10 * scaleFactor;   % извилистость
    ridgeOctaves = 8;
    % Один мощный направленный шум (можно несколько направлений для густоты)
    mountainNoise = zeros(targaSize, targaSize);
    for d = 1:5
        angle = rand() * pi;
        mountainNoise = mountainNoise + generateDirectionalRidgeNoise(targaSize, ...
            ridgeSigma0, ridgeWarp, ridgeOctaves, angle);
    end
    mountainNoise = mountainNoise / (max(abs(mountainNoise(:))) + 1e-8);

    % ---------- 3. Базовая высота (плавный купол) ----------
    % Высота гор в центре = 0.9, равнина = 0.5
    baseHeight = 0.5 + 0.4 * mountShape;   % от 0.5 до 0.9
    % Для низин: 0.5 - 0.35 * basinShape (от 0.5 до 0.15)
    baseHeight = baseHeight - 0.35 * basinShape;

    % ---------- 4. Амплитуда хребтов зависит от крутизны склона ----------
    % Вычисляем градиент базовой высоты (насколько круто меняется высота)
    [gx, gy] = gradient(baseHeight);
    slopeMagnitude = sqrt(gx.^2 + gy.^2);
    % Нормируем крутизну (максимум 1)
    slopeMagnitude = slopeMagnitude / (max(slopeMagnitude(:)) + 1e-8);
    % Амплитуда хребтов: на крутых склонах больше, на пологих меньше
    ridgeAmplitude = 0.5 * slopeMagnitude .* mountShape;   % зависит и от крутизны, и от близости к горе

    % ---------- 5. Сборка высоты ----------
    % Финальный шум = направленные хребты, взвешенные по амплитуде
    finalNoise = mountainNoise .* ridgeAmplitude;

    % Итоговая высота
    finalHeight = baseHeight + finalNoise;

    % Ограничиваем диапазон
    finalHeight = max(0, min(1, finalHeight));

    % Лёгкое сглаживание, чтобы убрать артефакты, но не размыть хребты
    finalHeight = imgaussfilt(finalHeight, 0.4);

    % ---------- 6. Сохранение ----------
    gray = uint8(finalHeight * 255);
    rgba = cat(3, gray, gray, gray, 255*ones(size(gray),'uint8'));

    [file, path] = uiputfile('*.tga','Сохранить Targa-файл');
    if isequal(file,0), return; end
    write_tga32(fullfile(path, file), rgba);
    msgbox(sprintf('Targa сохранён.\nРазмер: %dx%d\nИгровой размер: %d\nMax Height: %d',...
           targaSize, targaSize, mapSize, maxH), 'Успех');
end

    % -------- Вспомогательные генераторы шума --------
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

    function noise = generateDirectionalBasinNoise(sz, sigma0, warpAmp, octaves, angle)
        noise = generateDirectionalRidgeNoise(sz, sigma0, warpAmp, octaves, angle);
        noise = -abs(noise);
    end

    function noise = generateSmoothNoise(sz, sigma0, warpAmp, octaves)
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

    updateMiniMapRGB();
end

% ========== Запись 32-битного TGA ==========
function write_tga32(filename, rgba)
    [height, width, ~] = size(rgba);
    header = zeros(1,18,'uint8');
    header(2) = 0;
    header(3) = 2;
    header(9:10) = 0;
    header(11:12) = 0;
    wb = typecast(uint16(width),'uint8');
    hb = typecast(uint16(height),'uint8');
    header(13) = wb(1); header(14) = wb(2);
    header(15) = hb(1); header(16) = hb(2);
    header(17) = 32;
    header(18) = 8;

    data = zeros(width * height * 4, 1, 'uint8');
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